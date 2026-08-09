// ElionUserManager.cpp
#include "ElionUserManager.h"
#include <iostream>

struct OBJECT;
extern OBJECT gObj[];
extern int gObjMax;

int ElionUserManager::CreateUser(SOCKET client, const std::string& account)
{
	std::lock_guard<std::mutex> lock(m_mutex);
	const int OBJ_START_INDEX = 2;
	const int OBJ_MAX_INDEX = gObjMax > 0 ? gObjMax : 1000;

	for (int i = OBJ_START_INDEX; i < OBJ_MAX_INDEX; ++i)
	{
		bool slotFree = true;
		for (const auto& pair : m_indexMap)
		{
			if (pair.first == i) { slotFree = false; break; }
		}
		if (slotFree)
		{
			UserInfo info;
			info.aIndex = i;
			info.account = account;
			info.inGame = false;
			m_users[client] = info;
			m_indexMap[i] = client;
			std::cout << "[UserManager] Created user account=" << account << " aIndex=" << i << std::endl;
			return i;
		}
	}
	std::cout << "[UserManager] FAILED: no free slot for account=" << account << std::endl;
	return -1;
}

void ElionUserManager::RemoveUser(SOCKET client)
{
	std::lock_guard<std::mutex> lock(m_mutex);
	auto it = m_users.find(client);
	if (it == m_users.end()) return;
	int aIndex = it->second.aIndex;
	m_indexMap.erase(aIndex);
	m_users.erase(it);
	std::cout << "[UserManager] Removed user aIndex=" << aIndex << std::endl;
}

int ElionUserManager::GetIndex(SOCKET client) const
{
	std::lock_guard<std::mutex> lock(m_mutex);
	auto it = m_users.find(client);
	if (it != m_users.end()) return it->second.aIndex;
	return -1;
}

SOCKET ElionUserManager::GetSocket(int aIndex) const
{
	std::lock_guard<std::mutex> lock(m_mutex);
	auto it = m_indexMap.find(aIndex);
	if (it != m_indexMap.end()) return it->second;
	return INVALID_SOCKET;
}

void ElionUserManager::SetInGame(SOCKET client, bool inGame)
{
	std::lock_guard<std::mutex> lock(m_mutex);
	auto it = m_users.find(client);
	if (it != m_users.end()) it->second.inGame = inGame;
}

bool ElionUserManager::IsInGame(SOCKET client) const
{
	std::lock_guard<std::mutex> lock(m_mutex);
	auto it = m_users.find(client);
	if (it != m_users.end()) return it->second.inGame;
	return false;
}

void ElionUserManager::SetCharacterName(SOCKET client, const std::string& name)
{
	std::lock_guard<std::mutex> lock(m_mutex);
	auto it = m_users.find(client);
	if (it != m_users.end()) it->second.charName = name;
}

std::string ElionUserManager::GetCharacterName(SOCKET client) const
{
	std::lock_guard<std::mutex> lock(m_mutex);
	auto it = m_users.find(client);
	if (it != m_users.end()) return it->second.charName;
	return "";
}