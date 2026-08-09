#ifndef __ELION_GAME_SERVER_H__
#define __ELION_GAME_SERVER_H__

#pragma once

#include <winsock2.h>
#include <vector>
#include <mutex>
#include <map>
#include <string>

#include "ElionPackets.h"
#include "ElionBlowfish.h"

class ElionGameServer
{
public:
	ElionGameServer();
	~ElionGameServer();

	bool Start(uint16_t port);
	void Stop();
	void AcceptClients();

	void HandleClient(SOCKET clientSocket);

private:
	struct Session
	{
		std::string account;
		std::vector<mu_uint8> recvBuffer;
		std::vector<ElionCharacterInfo> characters;
		bool allow = false;
	};

	void ProcessPacket(SOCKET client, const mu_uint8 *buffer, uint32_t size);
	void SendPayload(SOCKET client, const std::vector<mu_uint8> &payload);
	void Broadcast(const std::vector<mu_uint8> &payload, SOCKET exclude);

	ElionBlowfish *m_crypt;
	SOCKET m_listenSocket;
	std::vector<SOCKET> m_clients;
	std::map<SOCKET, Session> m_sessions;
	std::mutex m_mutex;
	bool m_running;
};

#define GAME_SERVER_RECV_BUFFER_SIZE 65535

#endif