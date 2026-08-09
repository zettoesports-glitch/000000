// ElionResponseBuilder.cpp
#include "ElionResponseBuilder.h"
#include "ElionProtocol.h"
#include "ElionPackets.h"
#include <cstring>

using namespace ElionResponseBuilder;

std::vector<uint8_t> ElionResponseBuilder::BuildConnect(uint8_t result, uint32_t sessionKey)
{
	std::vector<uint8_t> payload;
	WriteOpcode(payload, GS2CL_PROT_CONNECTED);
	WriteU8(payload, result);
	WriteU32(payload, sessionKey);
	return payload;
}

std::vector<uint8_t> ElionResponseBuilder::BuildLoginResponse(uint8_t result)
{
	std::vector<uint8_t> payload;
	WriteOpcode(payload, GS2CL_PROT_LOGIN);
	WriteU8(payload, result);
	return payload;
}

std::vector<uint8_t> ElionResponseBuilder::BuildCharacterList(const ElionCharacterInfo* chars, uint32_t count)
{
	std::vector<uint8_t> payload;
	WriteOpcode(payload, GS2CL_PROT_CHARACTERLIST);
	WriteU8(payload, static_cast<uint8_t>(count));
	for (uint32_t i = 0; i < count; ++i)
	{
		WriteU8(payload, chars[i].SlotIndex);
		WriteU8(payload, chars[i].Class);
		WriteU8(payload, chars[i].SubClass);
		WriteU8(payload, chars[i].ControlCode);
		WriteU8(payload, chars[i].PkLevel);
		WriteU8(payload, static_cast<uint8_t>(chars[i].GuildStatus));
		WriteU16(payload, chars[i].Level);
		WriteU8(payload, chars[i].DarkRavenLevel);
		WriteString(payload, chars[i].Name.c_str(), 10);
	}
	return payload;
}

std::vector<uint8_t> ElionResponseBuilder::BuildCreateCharacter(const ElionCharacterInfo& info)
{
	std::vector<uint8_t> payload;
	WriteOpcode(payload, GS2CL_PROT_CREATECHARACTER);
	WriteU8(payload, info.ResponseCode);
	WriteU8(payload, info.SlotIndex);
	WriteU8(payload, info.Class);
	WriteU8(payload, info.SubClass);
	WriteU8(payload, info.ControlCode);
	WriteU8(payload, info.PkLevel);
	WriteU8(payload, static_cast<uint8_t>(info.GuildStatus));
	WriteU16(payload, info.Level);
	WriteU8(payload, info.DarkRavenLevel);
	WriteString(payload, info.Name.c_str(), 10);
	return payload;
}

std::vector<uint8_t> ElionResponseBuilder::BuildDeleteCharacter(uint8_t result, uint8_t slot)
{
	std::vector<uint8_t> payload;
	WriteOpcode(payload, GS2CL_PROT_DELETECHARACTER);
	WriteU8(payload, result);
	WriteU8(payload, slot);
	return payload;
}

std::vector<uint8_t> ElionResponseBuilder::BuildSelectCharacter(const ElionCharacterInfo& info,
	uint8_t map, float angle, uint32_t x, uint32_t y, uint32_t z)
{
	std::vector<uint8_t> payload;
	WriteOpcode(payload, GS2CL_PROT_SELECTCHARACTER);
	WriteU8(payload, info.Class);
	WriteU8(payload, info.SubClass);
	WriteU8(payload, info.ControlCode);
	WriteU8(payload, info.PkLevel);
	WriteU16(payload, info.Level);
	WriteU8(payload, map);
	WriteFloat(payload, angle);
	WriteU32(payload, x);
	WriteU32(payload, y);
	WriteU32(payload, z);
	WriteString(payload, info.Name.c_str(), 10);
	return payload;
}

std::vector<uint8_t> ElionResponseBuilder::BuildLogoutResponse(uint8_t type)
{
	std::vector<uint8_t> payload;
	WriteOpcode(payload, GS2CL_PROT_LOGOUT);
	WriteU8(payload, type);
	return payload;
}

std::vector<uint8_t> ElionResponseBuilder::BuildViewportAddObject(const OBJECT* /*obj*/)
{
	std::vector<uint8_t> payload;
	WriteOpcode(payload, GS2CL_PROT_VIEWPORT_PACKAGE);
	return payload;
}

std::vector<uint8_t> ElionResponseBuilder::BuildViewportRemoveObject(uint16_t index)
{
	std::vector<uint8_t> payload;
	WriteOpcode(payload, GS2CL_PROT_VIEWPORT_PACKAGE);
	WriteU16(payload, index);
	return payload;
}

std::vector<uint8_t> ElionResponseBuilder::BuildViewportPackage()
{
	std::vector<uint8_t> payload;
	WriteOpcode(payload, GS2CL_PROT_VIEWPORT_PACKAGE);
	return payload;
}

std::vector<uint8_t> ElionResponseBuilder::BuildMoveObject(uint16_t index, uint8_t x, uint8_t y, float angle)
{
	std::vector<uint8_t> payload;
	WriteOpcode(payload, GS2CL_PROT_MOVE);
	WriteU16(payload, index);
	WriteU8(payload, x);
	WriteU8(payload, y);
	WriteFloat(payload, angle);
	return payload;
}

std::vector<uint8_t> ElionResponseBuilder::BuildDamage(uint16_t target, uint16_t damage, uint8_t flag)
{
	std::vector<uint8_t> payload;
	WriteOpcode(payload, GS2CL_PROT_DAMAGE);
	WriteU16(payload, target);
	WriteU16(payload, damage);
	WriteU8(payload, flag);
	return payload;
}

std::vector<uint8_t> ElionResponseBuilder::BuildSimpleDamage(uint16_t target, uint16_t damage)
{
	std::vector<uint8_t> payload;
	WriteOpcode(payload, GS2CL_PROT_SIMPLEDAMAGE);
	WriteU16(payload, target);
	WriteU16(payload, damage);
	return payload;
}

std::vector<uint8_t> ElionResponseBuilder::BuildKillPlayer(uint16_t target, uint16_t killer)
{
	std::vector<uint8_t> payload;
	WriteOpcode(payload, GS2CL_PROT_KILLPLAYER);
	WriteU16(payload, target);
	WriteU16(payload, killer);
	return payload;
}

std::vector<uint8_t> ElionResponseBuilder::BuildChat(const char* name, const char* message)
{
	std::vector<uint8_t> payload;
	WriteOpcode(payload, GS2CL_PROT_CHAT);
	WriteString(payload, name, 10);
	WriteString(payload, message, 255);
	return payload;
}

std::vector<uint8_t> ElionResponseBuilder::BuildNotice(const char* message)
{
	std::vector<uint8_t> payload;
	WriteOpcode(payload, GS2CL_PROT_NOTICE);
	WriteString(payload, message, 255);
	return payload;
}

std::vector<uint8_t> ElionResponseBuilder::BuildItemDrop(uint16_t index, uint16_t itemType, uint8_t x, uint8_t y)
{
	std::vector<uint8_t> payload;
	WriteOpcode(payload, GS2CL_PROT_PICKITEM);
	WriteU16(payload, index);
	WriteU16(payload, itemType);
	WriteU8(payload, x);
	WriteU8(payload, y);
	return payload;
}

std::vector<uint8_t> ElionResponseBuilder::BuildItemInsert(uint8_t slot, const uint8_t* itemData, uint32_t len)
{
	std::vector<uint8_t> payload;
	WriteOpcode(payload, GS2CL_PROT_ITEMINSERT);
	WriteU8(payload, slot);
	payload.insert(payload.end(), itemData, itemData + len);
	return payload;
}

std::vector<uint8_t> ElionResponseBuilder::BuildItemDelete(uint8_t slot)
{
	std::vector<uint8_t> payload;
	WriteOpcode(payload, GS2CL_PROT_ITEMDELETE);
	WriteU8(payload, slot);
	return payload;
}

std::vector<uint8_t> ElionResponseBuilder::BuildItemModify(uint8_t slot, const uint8_t* itemData, uint32_t len)
{
	std::vector<uint8_t> payload;
	WriteOpcode(payload, GS2CL_PROT_ITEMMODIFY);
	WriteU8(payload, slot);
	payload.insert(payload.end(), itemData, itemData + len);
	return payload;
}

std::vector<uint8_t> ElionResponseBuilder::BuildLevelUp(uint16_t /*index*/, uint16_t level)
{
	std::vector<uint8_t> payload;
	WriteOpcode(payload, GS2CL_PROT_INCREASESTAT);
	WriteU16(payload, level);
	return payload;
}

std::vector<uint8_t> ElionResponseBuilder::BuildStatIncrease(uint8_t stat, uint16_t value)
{
	std::vector<uint8_t> payload;
	WriteOpcode(payload, GS2CL_PROT_INCREASESTAT);
	WriteU8(payload, stat);
	WriteU16(payload, value);
	return payload;
}

std::vector<uint8_t> ElionResponseBuilder::BuildLifeMana(uint16_t life, uint16_t mana, uint16_t shield, uint16_t bp)
{
	std::vector<uint8_t> payload;
	WriteU16(payload, life);
	WriteU16(payload, mana);
	WriteU16(payload, shield);
	WriteU16(payload, bp);
	return payload;
}

std::vector<uint8_t> ElionResponseBuilder::BuildPartyRequest(const char* name)
{
	std::vector<uint8_t> payload;
	WriteOpcode(payload, GS2CL_PROT_PARTYREQUEST);
	WriteString(payload, name, 10);
	return payload;
}

std::vector<uint8_t> ElionResponseBuilder::BuildPartyResult(uint8_t result)
{
	std::vector<uint8_t> payload;
	WriteOpcode(payload, GS2CL_PROT_PARTYRESULT);
	WriteU8(payload, result);
	return payload;
}

std::vector<uint8_t> ElionResponseBuilder::BuildTradeRequest(const char* name)
{
	std::vector<uint8_t> payload;
	WriteOpcode(payload, GS2CL_PROT_TRADEREQUEST);
	WriteString(payload, name, 10);
	return payload;
}

std::vector<uint8_t> ElionResponseBuilder::BuildTradeResult(uint8_t result)
{
	std::vector<uint8_t> payload;
	WriteOpcode(payload, GS2CL_PROT_TRADERESULT);
	WriteU8(payload, result);
	return payload;
}

std::vector<uint8_t> ElionResponseBuilder::BuildGuildCreateResult(uint8_t result)
{
	std::vector<uint8_t> payload;
	WriteOpcode(payload, GS2CL_PROT_CREATEGUILD);
	WriteU8(payload, result);
	return payload;
}

std::vector<uint8_t> ElionResponseBuilder::BuildGuildInfo(const char* name, const char* master, uint8_t count,
	uint8_t status, uint8_t type, const char* notice)
{
	std::vector<uint8_t> payload;
	WriteOpcode(payload, GS2CL_PROT_GUILDINFO);
	WriteString(payload, name, 8);
	WriteString(payload, master, 10);
	WriteU8(payload, count);
	WriteU8(payload, status);
	WriteU8(payload, type);
	WriteString(payload, notice, 60);
	return payload;
}

std::vector<uint8_t> ElionResponseBuilder::BuildBloodCastleState(uint8_t state, uint8_t time)
{
	std::vector<uint8_t> payload;
	WriteOpcode(payload, GS2CL_PROT_BLOODCASTLE);
	WriteU8(payload, state);
	WriteU8(payload, time);
	return payload;
}

std::vector<uint8_t> ElionResponseBuilder::BuildEventEnterResult(uint8_t result)
{
	std::vector<uint8_t> payload;
	WriteOpcode(payload, GS2CL_PROT_EVENTENTER);
	WriteU8(payload, result);
	return payload;
}

std::vector<uint8_t> ElionResponseBuilder::BuildHelperStartResult(uint8_t result)
{
	std::vector<uint8_t> payload;
	WriteOpcode(payload, GS2CL_PROT_HELPERSTART);
	WriteU8(payload, result);
	return payload;
}

std::vector<uint8_t> ElionResponseBuilder::BuildHelperStop()
{
	std::vector<uint8_t> payload;
	WriteOpcode(payload, GS2CL_PROT_HELPERSTOP);
	return payload;
}

void ElionResponseBuilder::WriteString(std::vector<uint8_t>& payload, const char* str, uint16_t limit)
{
	uint16_t len = 0;
	if (str)
	{
		len = static_cast<uint16_t>(std::strlen(str));
		if (len > limit) len = limit;
	}
	WriteU16(payload, len);
	if (len > 0)
	{
		payload.insert(payload.end(), str, str + len);
	}
}