// ConnectServer/ElionConnectServerClient.cpp

#include "ElionConnectServerClient.h"
#include <iostream>
#include <cstring>

bool ElionConnectServerClient::Connect(const char* ip, uint16_t port)
{
	m_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (m_socket == INVALID_SOCKET)
	{
		std::cout << "[ConnectServer] Failed to create socket" << std::endl;
		return false;
	}
	SOCKADDR_IN addr;
	std::memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_port = htons(port);
	addr.sin_addr.s_addr = inet_addr(ip);

	if (connect(m_socket, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR)
	{
		std::cout << "[ConnectServer] Failed to connect to " << ip << ":" << port << std::endl;
		closesocket(m_socket);
		m_socket = INVALID_SOCKET;
		return false;
	}
	std::cout << "[ConnectServer] Connected to " << ip << ":" << port << std::endl;
	return true;
}

void ElionConnectServerClient::Disconnect()
{
	if (m_socket != INVALID_SOCKET)
	{
		closesocket(m_socket);
		m_socket = INVALID_SOCKET;
	}
}

bool ElionConnectServerClient::IsConnected() const
{
	return m_socket != INVALID_SOCKET;
}

bool ElionConnectServerClient::RegisterGameServer(uint16_t /*serverCode*/, uint16_t /*port*/, const char* /*name*/)
{
	// TODO: implementar protocolo de registro no ConnectServer
	return false;
}

void ElionConnectServerClient::ProcessRecv()
{
	// TODO: processar respostas do ConnectServer
}