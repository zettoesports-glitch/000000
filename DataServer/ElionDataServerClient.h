// ElionDataServerClient.h
#ifndef __ELION_DATA_SERVER_CLIENT_H__
#define __ELION_DATA_SERVER_CLIENT_H__

#pragma once

#include <winsock2.h>
#include <string>
#include <vector>
#include <cstdint>
#include <functional>

#pragma pack(push, 1)
struct SDHP_GETCHARLIST { PBMSG_HEAD h; char Id[10]; short Number; };
struct SDHP_CREATECHAR { PBMSG_HEAD h; short Number; char AccountId[10]; char Name[10]; BYTE Class; };
struct SDHP_CREATECHAR_RESULT { PBMSG_HEAD h; BYTE Result; short Number; char AccountId[10]; };
struct SDHP_DELCHAR { PBMSG_HEAD h; short Number; char AccountId[10]; char Name[10]; BYTE Guild; };
struct SDHP_DELCHAR_RESULT { PBMSG_HEAD h; BYTE Result; short Number; char AccountId[10]; };
#pragma pack(pop)

class ElionDataServerClient
{
public:
	static ElionDataServerClient& Instance()
	{
		static ElionDataServerClient instance;
		return instance;
	}

	bool Connect(const char* ip, uint16_t port);
	void Disconnect();
	bool IsConnected() const;

	bool RequestCharacterList(int aIndex, const char* account);
	bool CreateCharacter(int aIndex, const char* account, const char* name, uint8_t classIndex);
	bool DeleteCharacter(int aIndex, const char* account, const char* name);
	void ProcessRecv();

	void SetCharListCallback(std::function<void(int aIndex, const std::vector<uint8_t>& data)> cb);
	void SetCreateCharCallback(std::function<void(int aIndex, uint8_t result)> cb);
	void SetDeleteCharCallback(std::function<void(int aIndex, uint8_t result)> cb);

private:
	ElionDataServerClient() : m_socket(INVALID_SOCKET) {}
	~ElionDataServerClient() { Disconnect(); }

	SOCKET m_socket;
	std::vector<uint8_t> m_recvBuffer;
	std::function<void(int, const std::vector<uint8_t>&)> m_charListCb;
	std::function<void(int, uint8_t)> m_createCharCb;
	std::function<void(int, uint8_t)> m_deleteCharCb;

	bool SendPacket(const void* data, int len);
};

#define g_ElionDataServer ElionDataServerClient::Instance()

#endif