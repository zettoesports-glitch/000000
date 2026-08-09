// ElionResponseBuilder.h
#ifndef __ELION_RESPONSE_BUILDER_H__
#define __ELION_RESPONSE_BUILDER_H__

#pragma once

#include <vector>
#include <cstdint>
#include <string>

struct OBJECT;
struct ElionCharacterInfo;

namespace ElionResponseBuilder
{
	std::vector<uint8_t> BuildConnect(uint8_t result, uint32_t sessionKey);
	std::vector<uint8_t> BuildLoginResponse(uint8_t result);
	std::vector<uint8_t> BuildCharacterList(const ElionCharacterInfo* chars, uint32_t count);
	std::vector<uint8_t> BuildCreateCharacter(const ElionCharacterInfo& info);
	std::vector<uint8_t> BuildDeleteCharacter(uint8_t result, uint8_t slot);
	std::vector<uint8_t> BuildSelectCharacter(const ElionCharacterInfo& info,
		uint8_t map, float angle, uint32_t x, uint32_t y, uint32_t z);
	std::vector<uint8_t> BuildLogoutResponse(uint8_t type);

	std::vector<uint8_t> BuildViewportAddObject(const OBJECT* obj);
	std::vector<uint8_t> BuildViewportRemoveObject(uint16_t index);
	std::vector<uint8_t> BuildViewportPackage();

	std::vector<uint8_t> BuildMoveObject(uint16_t index, uint8_t x, uint8_t y, float angle);
	std::vector<uint8_t> BuildDamage(uint16_t target, uint16_t damage, uint8_t flag);
	std::vector<uint8_t> BuildSimpleDamage(uint16_t target, uint16_t damage);
	std::vector<uint8_t> BuildKillPlayer(uint16_t target, uint16_t killer);

	std::vector<uint8_t> BuildChat(const char* name, const char* message);
	std::vector<uint8_t> BuildNotice(const char* message);

	std::vector<uint8_t> BuildItemDrop(uint16_t index, uint16_t itemType, uint8_t x, uint8_t y);
	std::vector<uint8_t> BuildItemInsert(uint8_t slot, const uint8_t* itemData, uint32_t len);
	std::vector<uint8_t> BuildItemDelete(uint8_t slot);
	std::vector<uint8_t> BuildItemModify(uint8_t slot, const uint8_t* itemData, uint32_t len);

	std::vector<uint8_t> BuildLevelUp(uint16_t index, uint16_t level);
	std::vector<uint8_t> BuildStatIncrease(uint8_t stat, uint16_t value);
	std::vector<uint8_t> BuildLifeMana(uint16_t life, uint16_t mana, uint16_t shield, uint16_t bp);

	std::vector<uint8_t> BuildPartyRequest(const char* name);
	std::vector<uint8_t> BuildPartyResult(uint8_t result);

	std::vector<uint8_t> BuildTradeRequest(const char* name);
	std::vector<uint8_t> BuildTradeResult(uint8_t result);

	std::vector<uint8_t> BuildGuildCreateResult(uint8_t result);
	std::vector<uint8_t> BuildGuildInfo(const char* name, const char* master, uint8_t count,
		uint8_t status, uint8_t type, const char* notice);

	std::vector<uint8_t> BuildBloodCastleState(uint8_t state, uint8_t time);
	std::vector<uint8_t> BuildEventEnterResult(uint8_t result);

	std::vector<uint8_t> BuildHelperStartResult(uint8_t result);
	std::vector<uint8_t> BuildHelperStop();

	inline void WriteOpcode(std::vector<uint8_t>& payload, uint16_t opcode)
	{
		payload.push_back(static_cast<uint8_t>(opcode & 0xFF));
		payload.push_back(static_cast<uint8_t>((opcode >> 8) & 0xFF));
	}

	void WriteString(std::vector<uint8_t>& payload, const char* str, uint16_t limit = 255);

	inline void WriteFloat(std::vector<uint8_t>& payload, float value)
	{
		const uint8_t* p = reinterpret_cast<const uint8_t*>(&value);
		payload.insert(payload.end(), p, p + 4);
	}

	inline void WriteU8(std::vector<uint8_t>& payload, uint8_t value)
	{
		payload.push_back(value);
	}

	inline void WriteU16(std::vector<uint8_t>& payload, uint16_t value)
	{
		payload.push_back(static_cast<uint8_t>(value & 0xFF));
		payload.push_back(static_cast<uint8_t>((value >> 8) & 0xFF));
	}

	inline void WriteU32(std::vector<uint8_t>& payload, uint32_t value)
	{
		payload.push_back(static_cast<uint8_t>(value & 0xFF));
		payload.push_back(static_cast<uint8_t>((value >> 8) & 0xFF));
		payload.push_back(static_cast<uint8_t>((value >> 16) & 0xFF));
		payload.push_back(static_cast<uint8_t>((value >> 24) & 0xFF));
	}
}

#endif