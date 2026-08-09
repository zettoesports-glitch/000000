// ElionEventHook.cpp
#include "ElionEventHook.h"
#include "ElionUserManager.h"
#include "ElionGameServer.h"
#include "../Protocol/ElionResponseBuilder.h"
#include <iostream>

struct OBJECT;
extern OBJECT gObj[];
extern ElionGameServer g_ElionServer;

void ElionHook_Move(int aIndex, uint8_t x, uint8_t y)
{
	SOCKET client = g_ElionUserManager.GetSocket(aIndex);
	if (client == INVALID_SOCKET) return;
	auto packet = ElionResponseBuilder::BuildMoveObject(static_cast<uint16_t>(aIndex), x, y, 0.0f);
	g_ElionServer.SendPayload(client, packet);
}

void ElionHook_Attack(int aIndex, int targetIndex, int damage, uint8_t flag)
{
	SOCKET client = g_ElionUserManager.GetSocket(aIndex);
	if (client == INVALID_SOCKET) return;
	auto packet = ElionResponseBuilder::BuildDamage(static_cast<uint16_t>(targetIndex),
		static_cast<uint16_t>(damage), flag);
	g_ElionServer.SendPayload(client, packet);
}

void ElionHook_Chat(int aIndex, const char* message)
{
	std::string charName = g_ElionUserManager.GetCharacterName(
		g_ElionUserManager.GetSocket(aIndex));
	auto packet = ElionResponseBuilder::BuildChat(charName.c_str(), message);
	(void)aIndex;
}

void ElionHook_ViewportAdd(int aIndex, int targetIndex)
{
	SOCKET client = g_ElionUserManager.GetSocket(aIndex);
	if (client == INVALID_SOCKET) return;
	(void)targetIndex;
}

void ElionHook_ViewportRemove(int aIndex, int targetIndex)
{
	SOCKET client = g_ElionUserManager.GetSocket(aIndex);
	if (client == INVALID_SOCKET) return;
	auto packet = ElionResponseBuilder::BuildViewportRemoveObject(static_cast<uint16_t>(targetIndex));
	g_ElionServer.SendPayload(client, packet);
}

void ElionHook_LevelUp(int aIndex, uint16_t newLevel)
{
	SOCKET client = g_ElionUserManager.GetSocket(aIndex);
	if (client == INVALID_SOCKET) return;
	auto packet = ElionResponseBuilder::BuildLevelUp(static_cast<uint16_t>(aIndex), newLevel);
	g_ElionServer.SendPayload(client, packet);
}

void ElionHook_Die(int aIndex, int killerIndex)
{
	SOCKET client = g_ElionUserManager.GetSocket(aIndex);
	if (client == INVALID_SOCKET) return;
	auto packet = ElionResponseBuilder::BuildKillPlayer(static_cast<uint16_t>(aIndex),
		static_cast<uint16_t>(killerIndex));
	g_ElionServer.SendPayload(client, packet);
}

void ElionHook_ItemDrop(uint16_t itemIndex, uint16_t itemType, uint8_t x, uint8_t y)
{
	auto packet = ElionResponseBuilder::BuildItemDrop(itemIndex, itemType, x, y);
	(void)itemIndex; (void)itemType; (void)x; (void)y;
}

void ElionHook_ItemPick(int aIndex, uint16_t itemIndex)
{
	SOCKET client = g_ElionUserManager.GetSocket(aIndex);
	if (client == INVALID_SOCKET) return;
	(void)itemIndex;
}

void ElionHook_Notice(const char* message)
{
	auto packet = ElionResponseBuilder::BuildNotice(message);
	g_ElionServer.Broadcast(packet, INVALID_SOCKET);
}

void ElionHook_PlayerEnter(int aIndex)
{
	g_ElionUserManager.SetInGame(g_ElionUserManager.GetSocket(aIndex), true);
	std::cout << "[Hook] Player entered game: aIndex=" << aIndex << std::endl;
}

void ElionHook_PlayerLeave(int aIndex)
{
	g_ElionUserManager.SetInGame(g_ElionUserManager.GetSocket(aIndex), false);
	std::cout << "[Hook] Player left game: aIndex=" << aIndex << std::endl;
}