// ConnectServer/ElionConnectServerClient.h
// Cliente TCP que se conecta ao ConnectServer do MGM (345345).
// Placeholder - usado para registrar este GameServer na lista de servidores.

#ifndef __ELION_CONNECT_SERVER_CLIENT_H__
#define __ELION_CONNECT_SERVER_CLIENT_H__

#pragma once

#include <winsock2.h>
#include <string>
#include <cstdint>

class ElionConnectServerClient
{
public:
	static ElionConnectServerClient& Instance()
	{
		static ElionConnectServerClient instance;
		return instance;
	}

	bool Connect(const char* ip, uint16_t port);
	void Disconnect();
	bool IsConnected() const;
	bool RegisterGameServer(uint16_t serverCode, uint16_t port, const char* name);
	void ProcessRecv();

private:
	ElionConnectServerClient() : m_socket(INVALID_SOCKET) {}
	~ElionConnectServerClient() { Disconnect(); }

	SOCKET m_socket;
};

#define g_ElionConnectServer ElionConnectServerClient::Instance()

#endif