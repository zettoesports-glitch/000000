// ElionGameServer.cpp — VERSAO ATUALIZADA
#include "ElionGameServer.h"
#include "../Protocol/PacketParser.h"
#include "../Protocol/ElionResponseBuilder.h"
#include "ElionUserManager.h"
#include "ElionJoinServerClient.h"
#include "ElionDataServerClient.h"
#include "ElionEventHook.h"
#include <iostream>
#include <cstring>
#include <thread>
#include <iterator>

using namespace ElionPackets;

static const mu_uint8 g_GameServerKey[ElionBlowfish::KeyLength] = {
	0xb7, 0xee, 0xeb, 0x23, 0x2b, 0xee, 0xff, 0xf0, 0x42, 0x35, 0x3f, 0x9e,
	0xdc, 0xa8, 0x74, 0xd1, 0xf8, 0x61, 0x78, 0xfa, 0x2f, 0xd1, 0xb2, 0x4a,
	0x71, 0xb0, 0xcf, 0x9e, 0xf9, 0x96, 0x4a, 0x26, 0x26, 0xf2, 0x69, 0x40,
	0x6f, 0x90, 0x70, 0x17, 0xd2, 0xce, 0xf5, 0xd3, 0xe4, 0x00, 0x80, 0x21,
	0x97, 0xef, 0x73, 0xcc, 0xc2, 0x4c, 0xb3, 0x7c,
};

// Instancia global
ElionGameServer g_ElionServer;

ElionGameServer::ElionGameServer()
	: m_crypt(nullptr)
	, m_listenSocket(INVALID_SOCKET)
	, m_running(false)
{
}

ElionGameServer::~ElionGameServer()
{
	Stop();
	delete m_crypt;
	m_crypt = nullptr;
}

bool ElionGameServer::Start(uint16_t port)
{
	m_crypt = new ElionBlowfish(g_GameServerKey, sizeof(g_GameServerKey));

	m_listenSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (m_listenSocket == INVALID_SOCKET)
	{
		std::cout << "Failed to create listening socket" << std::endl;
		return false;
	}

	BOOL reuse = TRUE;
	setsockopt(m_listenSocket, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<char *>(&reuse), sizeof(reuse));

	SOCKADDR_IN address;
	std::memset(&address, 0, sizeof(address));
	address.sin_family = AF_INET;
	address.sin_addr.s_addr = htonl(INADDR_ANY);
	address.sin_port = htons(port);

	if (bind(m_listenSocket, reinterpret_cast<sockaddr *>(&address), sizeof(address)) == SOCKET_ERROR)
	{
		std::cout << "Failed to bind on port " << port << std::endl;
		closesocket(m_listenSocket);
		m_listenSocket = INVALID_SOCKET;
		return false;
	}

	if (listen(m_listenSocket, SOMAXCONN) == SOCKET_ERROR)
	{
		std::cout << "Failed to listen on port " << port << std::endl;
		closesocket(m_listenSocket);
		m_listenSocket = INVALID_SOCKET;
		return false;
	}

	// Conectar nos servidores MGM (ajustar IPs/portas conforme seu setup)
	g_ElionJoinServer.Connect("127.0.0.1", 55970);
	g_ElionDataServer.Connect("127.0.0.1", 55960);

	m_running = true;
	std::cout << "Elion GameServer started on port " << port << std::endl;
	return true;
}

void ElionGameServer::Stop()
{
	m_running = false;

	std::lock_guard<std::mutex> lock(m_mutex);
	for (SOCKET client : m_clients)
	{
		closesocket(client);
	}
	m_clients.clear();
	m_sessions.clear();

	if (m_listenSocket != INVALID_SOCKET)
	{
		closesocket(m_listenSocket);
		m_listenSocket = INVALID_SOCKET;
	}

	g_ElionJoinServer.Disconnect();
	g_ElionDataServer.Disconnect();
}

void ElionGameServer::AcceptClients()
{
	while (m_running)
	{
		SOCKET clientSocket = accept(m_listenSocket, nullptr, nullptr);
		if (clientSocket == INVALID_SOCKET)
		{
			if (m_running) std::cout << "Accept failed" << std::endl;
			break;
		}

		{
			std::lock_guard<std::mutex> lock(m_mutex);
			m_clients.push_back(clientSocket);
			m_sessions[clientSocket] = Session();
		}

		std::cout << "Client connected" << std::endl;
		std::thread([this, clientSocket]() { HandleClient(clientSocket); }).detach();
	}
}

void ElionGameServer::HandleClient(SOCKET clientSocket)
{
	uint8_t buffer[GAME_SERVER_RECV_BUFFER_SIZE];

	while (m_running)
	{
		int nrecv = recv(clientSocket, reinterpret_cast<char *>(buffer), sizeof(buffer), 0);
		if (nrecv <= 0) break;

		Session *session = nullptr;
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			auto it = m_sessions.find(clientSocket);
			if (it != m_sessions.end()) session = &it->second;
		}
		if (session == nullptr) break;

		session->recvBuffer.insert(session->recvBuffer.end(), buffer, buffer + nrecv);

		bool progress = true;
		while (progress && session->recvBuffer.size() >= 4)
		{
			progress = false;

			mu_uint32 frameSize =
				static_cast<mu_uint32>(session->recvBuffer[0]) |
				(static_cast<mu_uint32>(session->recvBuffer[1]) << 8) |
				(static_cast<mu_uint32>(session->recvBuffer[2]) << 16) |
				(static_cast<mu_uint32>(session->recvBuffer[3]) << 24);

			if (frameSize <= 4 ||
				(frameSize - 4) % CTS_ENCRYPTION_BLOCKSIZE != 0 ||
				session->recvBuffer.size() < frameSize)
			{
				break;
			}

			std::vector<mu_uint8> payload(session->recvBuffer.begin() + 4,
				session->recvBuffer.begin() + frameSize);

			session->recvBuffer.erase(session->recvBuffer.begin(),
				session->recvBuffer.begin() + frameSize);

			if (!m_crypt->Decrypt(payload.data(), payload.size()))
			{
				std::cout << "[CRYPTO] decrypt failed" << std::endl;
				break;
			}

			ProcessPacket(clientSocket, payload.data(), static_cast<uint32_t>(payload.size()));
			progress = true;
		}
	}

	// Cleanup
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		auto it = std::find(m_clients.begin(), m_clients.end(), clientSocket);
		if (it != m_clients.end()) m_clients.erase(it);

		// Remove do MGM tambem
		auto sit = m_sessions.find(clientSocket);
		if (sit != m_sessions.end() && sit->second.aIndex >= 0)
		{
			g_ElionUserManager.RemoveUser(clientSocket);
			ElionHook_PlayerLeave(sit->second.aIndex);
		}
		m_sessions.erase(clientSocket);
	}

	closesocket(clientSocket);
	std::cout << "Client disconnected" << std::endl;
}

void ElionGameServer::SendPayload(SOCKET client, const std::vector<mu_uint8> &payload)
{
	if (client == INVALID_SOCKET) return;

	mu_uint32 bodySize = static_cast<mu_uint32>(payload.size());
	bodySize = ((bodySize + CTS_ENCRYPTION_BLOCKSIZE - 1) / CTS_ENCRYPTION_BLOCKSIZE) * CTS_ENCRYPTION_BLOCKSIZE;
	if (bodySize == 0) return;

	std::vector<mu_uint8> frame(4 + bodySize);
	mu_uint32 total = 4 + bodySize;
	frame[0] = static_cast<mu_uint8>(total & 0xFF);
	frame[1] = static_cast<mu_uint8>((total >> 8) & 0xFF);
	frame[2] = static_cast<mu_uint8>((total >> 16) & 0xFF);
	frame[3] = static_cast<mu_uint8>((total >> 24) & 0xFF);

	std::copy(payload.begin(), payload.end(), frame.begin() + 4);

	if (!m_crypt->Encrypt(frame.data() + 4, bodySize)) return;

	send(client, reinterpret_cast<char *>(frame.data()), static_cast<int>(frame.size()), 0);
}

void ElionGameServer::Broadcast(const std::vector<mu_uint8> &payload, SOCKET exclude)
{
	(void)exclude;
	std::lock_guard<std::mutex> lock(m_mutex);
	for (SOCKET client : m_clients)
	{
		SendPayload(client, payload);
	}
}

void ElionGameServer::ProcessServerCallbacks()
{
	g_ElionJoinServer.ProcessRecv();
	g_ElionDataServer.ProcessRecv();
}

void ElionGameServer::ProcessPacket(SOCKET client, const mu_uint8 *buffer, uint32_t size)
{
	if (size < 2) return;

	uint16_t code = ParseCode(buffer, size);

	switch (code)
	{
	case GS2CL_PROT_CLIENTALLOW:
	{
		std::string version, serial;
		if (ParseClientAllow(buffer, size, version, serial))
		{
			std::cout << "[CLIENTALLOW] version=" << version << " serial=" << serial << std::endl;
		}
		SendPayload(client, ElionResponseBuilder::BuildConnect(0, 0x12345678));
		break;
	}

	case GS2CL_PROT_LOGIN:
		HandleLogin(client, buffer, size);
		break;

	case GS2CL_PROT_CREATECHARACTER:
		HandleCreateCharacter(client, buffer, size);
		break;

	case GS2CL_PROT_DELETECHARACTER:
	{
		mu_uint8 slotIndex = 0;
		if (!ParseSlotIndex(buffer, size, slotIndex)) break;
		std::cout << "[DELETE] slot=" << (int)slotIndex << std::endl;

		{
			std::lock_guard<std::mutex> lock(m_mutex);
			if (slotIndex < m_sessions[client].characters.size())
				m_sessions[client].characters.erase(m_sessions[client].characters.begin() + slotIndex);
		}
		SendPayload(client, ElionResponseBuilder::BuildDeleteCharacter(0, slotIndex));
		break;
	}

	case GS2CL_PROT_SELECTCHARACTER:
		HandleSelectCharacter(client, buffer, size);
		break;

	case GS2CL_PROT_LOGOUT:
	{
		mu_uint8 type = 0;
		if (ParseLogout(buffer, size, type))
		{
			std::cout << "[LOGOUT] type=" << (int)type << std::endl;
			SendPayload(client, ElionResponseBuilder::BuildLogoutResponse(type));
		}
		break;
	}

	case GS2CL_PROT_LIVE:
		break;

	case GS2CL_PROT_MOVE:
	case GS2CL_PROT_ATTACK:
	case GS2CL_PROT_HEROANGLE:
	case GS2CL_PROT_CHAT:
		// Delega pro PacketTranslator (ja mapeado)
		ElionPacketTranslator::OnClientPacket(
			reinterpret_cast<void*>(client), code, buffer + 2, size - 2);
		break;

	default:
		std::cout << "[UNKNOWN] protocol 0x" << std::hex << code << std::dec << " size=" << size << std::endl;
		break;
	}
}

void ElionGameServer::HandleLogin(SOCKET client, const mu_uint8 *buffer, uint32_t size)
{
	std::string username;
	mu_uint8 passwordHash[HASH_LENGTH];
	if (!ParseLogin(buffer, size, username, passwordHash)) return;

	// Cria usuario no MGM (slot no gObj[])
	int aIndex = g_ElionUserManager.CreateUser(client, username);
	if (aIndex < 0)
	{
		SendPayload(client, ElionResponseBuilder::BuildLoginResponse(1)); // LR_FAIL
		return;
	}

	{
		std::lock_guard<std::mutex> lock(m_mutex);
		m_sessions[client].account = username;
		m_sessions[client].allow = true;
		m_sessions[client].aIndex = aIndex;
	}

	std::cout << "[LOGIN] account: " << username << " aIndex=" << aIndex << std::endl;
	SendPayload(client, ElionResponseBuilder::BuildLoginResponse(0)); // LR_SUCCESS

	// Envia character list (stub - depois buscar do DataServer)
	std::vector<ElionCharacterInfo> chars;
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		chars = m_sessions[client].characters;
	}
	SendPayload(client, ElionResponseBuilder::BuildCharacterList(chars.data(), static_cast<uint32_t>(chars.size())));
}

void ElionGameServer::HandleCreateCharacter(SOCKET client, const mu_uint8 *buffer, uint32_t size)
{
	mu_uint8 classIndex = 0;
	std::string name;
	if (!ParseCreateCharacter(buffer, size, classIndex, name)) return;

	std::cout << "[CREATE] name=" << name << " class=" << (int)classIndex << std::endl;

	mu_uint8 slot = 0;
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		slot = static_cast<mu_uint8>(m_sessions[client].characters.size());
	}

	if (slot >= MAX_CHARACTERLIST_COUNT)
	{
		ElionCharacterInfo failed;
		std::memset(&failed, 0, sizeof(failed));
		failed.ResponseCode = 2; // CCR_NO_FREESLOT
		SendPayload(client, ElionResponseBuilder::BuildCreateCharacter(failed));
		return;
	}

	ElionCharacterInfo character;
	std::memset(&character, 0, sizeof(character));
	character.ResponseCode = 0;
	character.SlotIndex = slot;
	character.Class = classIndex;
	character.SubClass = 0;
	character.ControlCode = 0;
	character.PkLevel = 0;
	character.GuildStatus = -1;
	character.Level = 1;
	character.DarkRavenLevel = 0;
	character.Name = name;

	{
		std::lock_guard<std::mutex> lock(m_mutex);
		m_sessions[client].characters.push_back(character);
	}

	SendPayload(client, ElionResponseBuilder::BuildCreateCharacter(character));
}

void ElionGameServer::HandleSelectCharacter(SOCKET client, const mu_uint8 *buffer, uint32_t size)
{
	mu_uint8 slotIndex = 0;
	if (!ParseSlotIndex(buffer, size, slotIndex)) return;

	std::cout << "[SELECT] slot=" << (int)slotIndex << std::endl;

	ElionCharacterInfo character;
	std::memset(&character, 0, sizeof(character));
	character.GuildStatus = -1;
	character.Level = 1;
	character.DarkRavenLevel = 0;
	character.Class = 0;
	character.SubClass = 0;
	character.ControlCode = 0;
	character.PkLevel = 0;
	character.Name = "Hero";

	{
		std::lock_guard<std::mutex> lock(m_mutex);
		if (slotIndex < m_sessions[client].characters.size())
			character = m_sessions[client].characters[slotIndex];
	}

	// Atualiza nome no UserManager
	g_ElionUserManager.SetCharacterName(client, character.Name);

	// Marca como inGame
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		m_sessions[client].inGame = true;
	}

	// Hook de entrada no jogo
	int aIndex = g_ElionUserManager.GetIndex(client);
	if (aIndex >= 0) ElionHook_PlayerEnter(aIndex);

	SendPayload(client, ElionResponseBuilder::BuildSelectCharacter(character, 1, 90.0f, 125, 125, 0));
}