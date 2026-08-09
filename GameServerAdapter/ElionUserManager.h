// ElionUserManager.h
#ifndef __ELION_USER_MANAGER_H__
#define __ELION_USER_MANAGER_H__

#pragma once

#include <winsock2.h>
#include <map>
#include <mutex>
#include <string>

class ElionUserManager
{
public:
	static ElionUserManager& Instance()
	{
		static ElionUserManager instance;
		return instance;
	}

	int CreateUser(SOCKET client, const std::string& account);
	void RemoveUser(SOCKET client);
	int GetIndex(SOCKET client) const;
	SOCKET GetSocket(int aIndex) const;
	void SetInGame(SOCKET client, bool inGame);
	bool IsInGame(SOCKET client) const;
	void SetCharacterName(SOCKET client, const std::string& name);
	std::string GetCharacterName(SOCKET client) const;

private:
	ElionUserManager() = default;
	~ElionUserManager() = default;
	ElionUserManager(const ElionUserManager&) = delete;
	ElionUserManager& operator=(const ElionUserManager&) = delete;

	struct UserInfo
	{
		int aIndex = -1;
		bool inGame = false;
		std::string account;
		std::string charName;
	};

	mutable std::mutex m_mutex;
	std::map<SOCKET, UserInfo> m_users;
	std::map<int, SOCKET> m_indexMap;
};

#define g_ElionUserManager ElionUserManager::Instance()

#endif