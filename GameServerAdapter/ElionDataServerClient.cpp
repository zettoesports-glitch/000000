// ElionDataServerClient.cpp
#include "ElionDataServerClient.h"
#include <iostream>
#include <cstring>

bool ElionDataServerClient::Connect(const char* ip, uint16_t port)
{
	m_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (m_socket == INVALID_SOCKET)
	{
		std::cout << "[DataServer] Failed to create socket" << std::endl;
		return false;
	}
	SOCKADDR_IN addr;
	std::memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_port = htons(port);
	addr.sin_addr.s_addr = inet_addr(ip);

	if (connect(m_socket, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR)
	{
		std::cout << "[DataServer] Failed to connect to " << ip << ":" << port << std::endl;
		closesocket(m_socket);
		m_socket = INVALID_SOCKET;
		return false;
	}
	std::cout << "[DataServer] Connected to " << ip << ":" << port << std::endl;
	return true;
}

void ElionDataServerClient::Disconnect()
{
	if (m_socket != INVALID_SOCKET)
	{
		closesocket(m_socket);
		m_socket = INVALID_SOCKET;
	}
}

bool ElionDataServerClient::IsConnected() const
{
	return m_socket != INVALID_SOCKET;
}

bool ElionDataServerClient::RequestCharacterList(int aIndex, const char* account)
{
	if (!IsConnected()) return false;
	SDHP_GETCHARLIST msg;
	std::memset(&msg, 0, sizeof(msg));
	msg.h.set(0x01, sizeof(msg));
	msg.Number = static_cast<short>(aIndex);
	std::strncpy(msg.Id, account, sizeof(msg.Id) - 1);
	return SendPacket(&msg, sizeof(msg));
}

bool ElionDataServerClient::CreateCharacter(int aIndex, const char* account, const char* name, uint8_t classIndex)
{
	if (!IsConnected()) return false;
	SDHP_CREATECHAR msg;
	std::memset(&msg, 0, sizeof(msg));
	msg.h.set(0x04, sizeof(msg));
	msg.Number = static_cast<short>(aIndex);
	std::strncpy(msg.AccountId, account, sizeof(msg.AccountId) - 1);
	std::strncpy(msg.Name, name, sizeof(msg.Name) - 1);
	msg.Class = classIndex;
	return SendPacket(&msg, sizeof(msg));
}

bool ElionDataServerClient::DeleteCharacter(int aIndex, const char* account, const char* name)
{
	if (!IsConnected()) return false;
	SDHP_DELCHAR msg;
	std::memset(&msg, 0, sizeof(msg));
	msg.h.set(0x05, sizeof(msg));
	msg.Number = static_cast<short>(aIndex);
	std::strncpy(msg.AccountId, account, sizeof(msg.AccountId) - 1);
	std::strncpy(msg.Name, name, sizeof(msg.Name) - 1);
	return SendPacket(&msg, sizeof(msg));
}

void ElionDataServerClient::ProcessRecv()
{
	if (!IsConnected()) return;
	uint8_t buffer[8192];
	int nrecv = recv(m_socket, reinterpret_cast<char*>(buffer), sizeof(buffer), 0);
	if (nrecv <= 0)
	{
		std::cout << "[DataServer] Disconnected" << std::endl;
		Disconnect();
		return;
	}
	m_recvBuffer.insert(m_recvBuffer.end(), buffer, buffer + nrecv);

	while (m_recvBuffer.size() >= 3)
	{
		uint8_t type = m_recvBuffer[0];
		uint8_t headSize = m_recvBuffer[1];
		uint16_t packetSize = headSize;
		if (m_recvBuffer.size() < packetSize) break;

		std::vector<uint8_t> packet(m_recvBuffer.begin(), m_recvBuffer.begin() + packetSize);

		switch (type)
		{
		case 0x01:
			if (m_charListCb) m_charListCb(0, packet);
			break;
		case 0x04:
			if (m_createCharCb && packetSize >= sizeof(SDHP_CREATECHAR_RESULT))
			{
				auto* res = reinterpret_cast<SDHP_CREATECHAR_RESULT*>(packet.data());
				m_createCharCb(res->Number, res->Result);
			}
			break;
		case 0x05:
			if (m_deleteCharCb && packetSize >= sizeof(SDHP_DELCHAR_RESULT))
			{
				auto* res = reinterpret_cast<SDHP_DELCHAR_RESULT*>(packet.data());
				m_deleteCharCb(res->Number, res->Result);
			}
			break;
		}
		m_recvBuffer.erase(m_recvBuffer.begin(), m_recvBuffer.begin() + packetSize);
	}
}

void ElionDataServerClient::SetCharListCallback(std::function<void(int, const std::vector<uint8_t>&)> cb)
{
	m_charListCb = cb;
}

void ElionDataServerClient::SetCreateCharCallback(std::function<void(int, uint8_t)> cb)
{
	m_createCharCb = cb;
}

void ElionDataServerClient::SetDeleteCharCallback(std::function<void(int, uint8_t)> cb)
{
	m_deleteCharCb = cb;
}

bool ElionDataServerClient::SendPacket(const void* data, int len)
{
	if (m_socket == INVALID_SOCKET) return false;
	return send(m_socket, static_cast<const char*>(data), len, 0) == len;
}