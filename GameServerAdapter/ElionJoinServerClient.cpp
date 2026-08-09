// ElionJoinServerClient.cpp
#include "ElionJoinServerClient.h"
#include <iostream>
#include <cstring>

bool ElionJoinServerClient::Connect(const char* ip, uint16_t port)
{
	m_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (m_socket == INVALID_SOCKET)
	{
		std::cout << "[JoinServer] Failed to create socket" << std::endl;
		return false;
	}
	SOCKADDR_IN addr;
	std::memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_port = htons(port);
	addr.sin_addr.s_addr = inet_addr(ip);

	if (connect(m_socket, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR)
	{
		std::cout << "[JoinServer] Failed to connect to " << ip << ":" << port << std::endl;
		closesocket(m_socket);
		m_socket = INVALID_SOCKET;
		return false;
	}
	std::cout << "[JoinServer] Connected to " << ip << ":" << port << std::endl;
	return true;
}

void ElionJoinServerClient::Disconnect()
{
	if (m_socket != INVALID_SOCKET)
	{
		closesocket(m_socket);
		m_socket = INVALID_SOCKET;
	}
}

bool ElionJoinServerClient::IsConnected() const
{
	return m_socket != INVALID_SOCKET;
}

bool ElionJoinServerClient::ValidateAccount(int aIndex, const char* account, const char* passwordHash, const char* clientIp)
{
	if (!IsConnected()) return false;
	SDHP_ACCOUNTINFO msg;
	std::memset(&msg, 0, sizeof(msg));
	msg.h.set(0x01, sizeof(msg));
	msg.Number = static_cast<short>(aIndex);
	std::strncpy(msg.Id, account, sizeof(msg.Id) - 1);
	std::strncpy(msg.Pass, passwordHash, sizeof(msg.Pass) - 1);
	std::strncpy(msg.IpAddress, clientIp, sizeof(msg.IpAddress) - 1);
	return SendPacket(&msg, sizeof(msg));
}

void ElionJoinServerClient::ProcessRecv()
{
	if (!IsConnected()) return;
	uint8_t buffer[4096];
	int nrecv = recv(m_socket, reinterpret_cast<char*>(buffer), sizeof(buffer), 0);
	if (nrecv <= 0)
	{
		std::cout << "[JoinServer] Disconnected" << std::endl;
		Disconnect();
		return;
	}
	m_recvBuffer.insert(m_recvBuffer.end(), buffer, buffer + nrecv);

	while (m_recvBuffer.size() >= 3)
	{
		uint8_t type = m_recvBuffer[0];
		uint8_t size = m_recvBuffer[1];
		if (m_recvBuffer.size() < size) break;

		if (type == 0x01 && size == sizeof(SDHP_ACCOUNTINFO_RESULT) && m_callback)
		{
			SDHP_ACCOUNTINFO_RESULT* result = reinterpret_cast<SDHP_ACCOUNTINFO_RESULT*>(m_recvBuffer.data());
			m_callback(result->Number, result->Result == 0, result->Id);
		}
		m_recvBuffer.erase(m_recvBuffer.begin(), m_recvBuffer.begin() + size);
	}
}

void ElionJoinServerClient::SetAccountResultCallback(void (*callback)(int, bool, const char*))
{
	m_callback = callback;
}

bool ElionJoinServerClient::SendPacket(const void* data, int len)
{
	if (m_socket == INVALID_SOCKET) return false;
	return send(m_socket, static_cast<const char*>(data), len, 0) == len;
}