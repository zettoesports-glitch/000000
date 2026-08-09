// ElionJoinServerClient.h
#ifndef __ELION_JOIN_SERVER_CLIENT_H__
#define __ELION_JOIN_SERVER_CLIENT_H__

#pragma once

#include <winsock2.h>
#include <string>
#include <vector>
#include <cstdint>

#pragma pack(push, 1)
struct SDHP_ACCOUNTINFO
{
	PBMSG_HEAD h;
	char Id[10];
	char Pass[20];
	short Number;
	char IpAddress[16];
};

struct SDHP_ACCOUNTINFO_RESULT
{
	PBMSG_HEAD h;
	char Id[10];
	char Pass[20];
	short Number;
	char Result;
	char BlockCode;
	char IpAddress[16];
};
#pragma pack(pop)

class ElionJoinServerClient
{
public:
	static ElionJoinServerClient& Instance()
	{
		static ElionJoinServerClient instance;
		return instance;
	}

	bool Connect(const char* ip, uint16_t port);
	void Disconnect();
	bool IsConnected() const;
	bool ValidateAccount(int aIndex, const char* account, const char* passwordHash, const char* clientIp);
	void ProcessRecv();
	void SetAccountResultCallback(void (*callback)(int aIndex, bool success, const char* account));

private:
	ElionJoinServerClient() : m_socket(INVALID_SOCKET), m_callback(nullptr) {}
	~ElionJoinServerClient() { Disconnect(); }

	SOCKET m_socket;
	std::vector<uint8_t> m_recvBuffer;
	void (*m_callback)(int aIndex, bool success, const char* account);

	bool SendPacket(const void* data, int len);
};

#define g_ElionJoinServer ElionJoinServerClient::Instance()

#endif