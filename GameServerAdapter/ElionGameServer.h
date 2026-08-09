#ifndef __ELION_GAME_SERVER_H__
#define __ELION_GAME_SERVER_H__

#pragma once

#include <winsock2.h>
#include <vector>
#include <mutex>
#include <map>
#include <string>

#include "ElionProtocol.h"

class ElionGameServer
{
public:
	ElionGameServer();
	~ElionGameServer();

	bool Start(uint16_t port);
	void Stop();
	void AcceptClients();

	void HandleClient(SOCKET clientSocket);
	void ProcessPacket(SOCKET client, uint8_t *buffer, int size);
	void SendPacket(SOCKET client, uint8_t *buffer, int size);
	void Broadcast(uint8_t *buffer, int size, SOCKET exclude);

private:
	bool StreamReceive(SOCKET client, uint8_t *buffer, int size);

	SOCKET m_listenSocket;
	std::vector<SOCKET> m_clients;
	std::map<SOCKET, std::string> m_accounts;
	std::mutex m_mutex;
	bool m_running;
};

#define GAME_SERVER_RECV_BUFFER_SIZE 65535

#endif