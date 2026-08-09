// PacketTranslator.cpp — VERSAO ATUALIZADA
#include "ElionProtocol.h"
#include "ElionPackets.h"
#include "ElionResponseBuilder.h"
#include "../GameServerAdapter/ElionUserManager.h"
#include "../GameServerAdapter/ElionGameServer.h"

#include "Protocol.h"
#include "Attack.h"

extern OBJ gObj[];
extern void CGPositionRecv(PMSG_POSITION_RECV *lpMsg, int aIndex);
extern void CGChatRecv(PMSG_CHAT_RECV *lpMsg, int aIndex);
extern class CAttack gAttack;

namespace ElionPacketTranslator
{
	static int GetIndexFromSession(void* session)
	{
		return g_ElionUserManager.GetIndex((SOCKET)session);
	}

	static void HandleMove(void *session, const uint8_t *payload, uint32_t length)
	{
		int aIndex = GetIndexFromSession(session);
		if (aIndex < 0) return;

		ElionReader reader(payload, length);
		uint8_t x, y;
		if (!reader.ReadU8(x) || !reader.ReadU8(y)) return;

		PMSG_POSITION_RECV msg;
		msg.header.set(PROTOCOL_CODE3, sizeof(msg));
		msg.x = x;
		msg.y = y;

		CGPositionRecv(&msg, aIndex);
	}

	static void HandleAttack(void *session, const uint8_t *payload, uint32_t length)
	{
		int aIndex = GetIndexFromSession(session);
		if (aIndex < 0) return;

		ElionReader reader(payload, length);
		int16_t targetKey;
		if (!reader.ReadS16(targetKey)) return;

		// Pega a direcao do cache de HEROANGLE da sessao
		uint8_t dir = 0;
		// TODO: acessar session->lastDir (precisa de lookup reverso ou cache global)

		PMSG_ATTACK_RECV msg;
		msg.header.set(PROTOCOL_CODE2, sizeof(msg));
		msg.index[0] = static_cast<BYTE>(targetKey & 0xFF);
		msg.index[1] = static_cast<BYTE>((targetKey >> 8) & 0xFF);
		msg.action = 0;
		msg.dir = dir;

		gAttack.CGAttackRecv(&msg, aIndex);
	}

	static void HandleHeroAngle(void *session, const uint8_t *payload, uint32_t length)
	{
		ElionReader reader(payload, length);
		float angle;
		if (!reader.ReadFloat(angle)) return;

		uint8_t dir = AngleToDir(angle);

		// TODO: guardar dir na sessao (precisa de acesso ao map de sessoes)
		(void)session; (void)dir;
	}

	static void HandleChat(void *session, const uint8_t *payload, uint32_t length)
	{
		int aIndex = GetIndexFromSession(session);
		if (aIndex < 0) return;

		ElionReader reader(payload, length);
		std::string message;
		if (!reader.ReadString(message, 255)) return;

		PMSG_CHAT_RECV msg;
		msg.header.set(PROTOCOL_CODE1, sizeof(msg));
		std::memset(msg.name, 0, sizeof(msg.name));
		std::string charName = g_ElionUserManager.GetCharacterName((SOCKET)session);
		std::strncpy(msg.name, charName.c_str(), sizeof(msg.name) - 1);
		std::memset(msg.message, 0, sizeof(msg.message));
		std::strncpy(msg.message, message.c_str(), sizeof(msg.message) - 1);

		CGChatRecv(&msg, aIndex);
	}

	void OnClientPacket(void *session, uint16_t code, const uint8_t *payload, uint32_t length)
	{
		switch (code)
		{
		case GS2CL_PROT_MOVE:      HandleMove(session, payload, length); break;
		case GS2CL_PROT_ATTACK:    HandleAttack(session, payload, length); break;
		case GS2CL_PROT_HEROANGLE: HandleHeroAngle(session, payload, length); break;
		case GS2CL_PROT_CHAT:      HandleChat(session, payload, length); break;
		default: break;
		}
	}
}