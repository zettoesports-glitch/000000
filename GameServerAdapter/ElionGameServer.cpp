#include "ElionGameServer.h"
#include "../Protocol/PacketParser.h"

#include <iostream>
#include <cstring>
#include <thread>
#include <chrono>

ElionGameServer::ElionGameServer()
	: m_listenSocket(INVALID_SOCKET)
	, m_running(false)
{
}

ElionGameServer::~ElionGameServer()
{
	Stop();
}

bool ElionGameServer::Start(uint16_t port)
{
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

	if (m_listenSocket != INVALID_SOCKET)
	{
		closesocket(m_listenSocket);
		m_listenSocket = INVALID_SOCKET;
	}
}

void ElionGameServer::AcceptClients()
{
	while (m_running)
	{
		SOCKET clientSocket = accept(m_listenSocket, nullptr, nullptr);
		if (clientSocket == INVALID_SOCKET)
		{
			if (m_running)
			{
				std::cout << "Accept failed" << std::endl;
			}
			break;
		}

		{
			std::lock_guard<std::mutex> lock(m_mutex);
			m_clients.push_back(clientSocket);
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
		int size = recv(clientSocket, reinterpret_cast<char *>(buffer), sizeof(buffer), 0);

		if (size <= 0)
		{
			break;
		}

		ProcessPacket(clientSocket, buffer, size);
	}

	{
		std::lock_guard<std::mutex> lock(m_mutex);
		auto it = std::find(m_clients.begin(), m_clients.end(), clientSocket);
		if (it != m_clients.end())
		{
			m_clients.erase(it);
		}
		m_accounts.erase(clientSocket);
	}

	closesocket(clientSocket);
	std::cout << "Client disconnected" << std::endl;
}

void ElionGameServer::ProcessPacket(SOCKET client, uint8_t *buffer, int size)
{
	if (size < static_cast<int>(sizeof(MU_CLIENT_TO_SERVER_HEADER)))
	{
		return;
	}

	uint16_t code = ParsePacketCode(buffer, size);

	switch (code)
	{
	case GS2CL_PROT_LIVE:
	{
		std::cout << "[LIVE] received" << std::endl;

		GS2CL_RECEIVE_NOTICE notice;
		std::memset(&notice, 0, sizeof(notice));
		notice.Header.Code = GS2CL_PROT_NOTICE;
		notice.Type = 0;
		notice.Count = 1;
		notice.Delay = 0;
		notice.Color = 0x00FFFFFF;
		notice.Speed = 10;
		const char *message = "Bem-vindo ao ElionMU Adapter!";
		std::memcpy(notice.Message, message, std::strlen(message) + 1);
		SendPacket(client, reinterpret_cast<uint8_t *>(&notice), sizeof(notice));
		break;
	}

	case GS2CL_PROT_CONNECTED:
	{
		std::cout << "[CONNECT] received" << std::endl;

		GS2CL_RECEIVE_CONNECT connectPacket;
		std::memset(&connectPacket, 0, sizeof(connectPacket));
		connectPacket.Header.Code = GS2CL_PROT_CONNECTED;
		connectPacket.Slot = 0;
		connectPacket.PasswordSecret = 0x12345678;
		SendPacket(client, reinterpret_cast<uint8_t *>(&connectPacket), sizeof(connectPacket));
		break;
	}

	case GS2CL_PROT_LOGIN:
	{
		CL2GS_REQUEST_LOGIN loginPacket;
		if (ParsePacketLogin(buffer, size, loginPacket))
		{
			std::string username(reinterpret_cast<char *>(loginPacket.Username));

			{
				std::lock_guard<std::mutex> lock(m_mutex);
				m_accounts[client] = username;
			}

			std::cout << "[LOGIN] account: " << username << std::endl;

			GS2CL_RESPONSE_LOGIN loginResponse;
			std::memset(&loginResponse, 0, sizeof(loginResponse));
			loginResponse.Header.Code = GS2CL_PROT_LOGIN;
			loginResponse.Response = 1;
			SendPacket(client, reinterpret_cast<uint8_t *>(&loginResponse), sizeof(loginResponse));

			GS2CL_RESPONSE_CHARACTERLIST listPacket;
			std::memset(&listPacket, 0, sizeof(listPacket));
			listPacket.Header.Code = GS2CL_PROT_CHARACTERLIST;
			listPacket.CharactersCount = 0;
			SendPacket(client, reinterpret_cast<uint8_t *>(&listPacket), sizeof(listPacket));
		}
		break;
	}

	case GS2CL_PROT_CHAT:
	{
		CL2GS_REQUEST_CHAT chatPacket;
		if (ParsePacketChat(buffer, size, chatPacket))
		{
			std::string name = "Adapter";
			std::string message(reinterpret_cast<char *>(chatPacket.Message));

			std::cout << "[CHAT] " << name << ": " << message << std::endl;

			GS2CL_RECEIVE_CHAT chatBroadcast;
			std::memset(&chatBroadcast, 0, sizeof(chatBroadcast));
			chatBroadcast.Header.Code = GS2CL_PROT_CHAT;
			chatBroadcast.Key = 0;
			std::memcpy(chatBroadcast.Name, name.c_str(), std::min<size_t>(name.size() + 1, CHARACTER_MAXIMUM));
			std::memcpy(chatBroadcast.Message, message.c_str(), std::min<size_t>(message.size() + 1, MAX_CHAT_SIZE));
			Broadcast(reinterpret_cast<uint8_t *>(&chatBroadcast), sizeof(chatBroadcast), INVALID_SOCKET);
		}
		break;
	}

	case GS2CL_PROT_LOGOUT:
	{
		std::cout << "[LOGOUT] received" << std::endl;

		GS2CL_RESPONSE_LOGOUT logoutPacket;
		std::memset(&logoutPacket, 0, sizeof(logoutPacket));
		logoutPacket.Header.Code = GS2CL_PROT_LOGOUT;
		logoutPacket.Type = 0;
		SendPacket(client, reinterpret_cast<uint8_t *>(&logoutPacket), sizeof(logoutPacket));
		break;
	}

	default:
		std::cout << "[UNKNOWN] protocol 0x" << std::hex << code << std::dec << " size=" << size << std::endl;
		break;
	}
}

void ElionGameServer::SendPacket(SOCKET client, uint8_t *buffer, int size)
{
	if (client == INVALID_SOCKET)
	{
		return;
	}

	send(client, reinterpret_cast<char *>(buffer), size, 0);
}

void ElionGameServer::Broadcast(uint8_t *buffer, int size, SOCKET exclude)
{
	std::lock_guard<std::mutex> lock(m_mutex);
	for (SOCKET client : m_clients)
	{
		if (client != exclude)
		{
			send(client, reinterpret_cast<char *>(buffer), size, 0);
		}
	}
}