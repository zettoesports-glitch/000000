#ifndef __ELION_PACKETS_H__
#define __ELION_PACKETS_H__

#pragma once

#include <cstdint>
#include <vector>
#include <string>
#include "ElionProtocol.h"

// Mirror of SHARED::CHARSET_PACKET (client)
struct ElionCharset
{
	mu_uint8 Enabled;
	mu_uint8 Type;
	mu_uint8 Level;
	mu_uint8 ExcOption;
	mu_uint8 SetOption;
	mu_uint16 Index;
};

// Character row used by CHARACTERLIST and CREATECHARACTER responses
struct ElionCharacterInfo
{
	mu_uint8 ResponseCode;
	mu_uint8 SlotIndex;
	mu_uint8 Class;
	mu_uint8 SubClass;
	mu_uint8 ControlCode;
	mu_uint8 PkLevel;
	mu_int16 GuildStatus;
	mu_uint16 Level;
	mu_uint16 DarkRavenLevel;
	std::string Name;
};

namespace ElionPackets
{
	static const mu_uint32 GAME_MAX_CLASS = 6;
	static const mu_uint32 GAME_MAX_EQUIPMENT = 12;
	static const mu_uint32 MAX_CHARACTERLIST_COUNT = 5;

	class Writer
	{
	public:
		Writer();

		void WriteU16(mu_uint16 value);
		void WriteU32(mu_uint32 value);
		void WriteBytes(const mu_uint8 *data, mu_uint32 length);
		void WriteString(const std::string &value);
		void WriteCharset(const ElionCharset &value);
		void WriteCharsetDefault(); // writes 5 zero bytes (empty equipment slot)

		const std::vector<mu_uint8> &Data() const { return m_data; }
		std::vector<mu_uint8> &Data() { return m_data; }

	private:
		std::vector<mu_uint8> m_data;
	};

	class Reader
	{
	public:
		Reader(const mu_uint8 *data, mu_uint32 length);

		bool ReadU8(mu_uint8 &value);
		bool ReadU16(mu_uint16 &value);
		bool ReadU32(mu_uint32 &value);
		bool ReadBytes(mu_uint8 *out, mu_uint32 length);
		bool ReadString(std::string &out, mu_uint32 limit);

	private:
		const mu_uint8 *m_data;
		mu_uint32 m_length;
		mu_uint32 m_offset;
	};

	// Payload builders (body only; no 4-byte size header).
	std::vector<mu_uint8> BuildConnect(mu_uint16 slot, mu_uint32 passwordSecret);
	std::vector<mu_uint8> BuildLoginResponse(mu_uint8 response);
	std::vector<mu_uint8> BuildCharacterList(const ElionCharacterInfo *characters, mu_uint32 count);
	std::vector<mu_uint8> BuildCreateCharacter(const ElionCharacterInfo &character);
	std::vector<mu_uint8> BuildDeleteCharacter(mu_uint8 responseCode, mu_uint8 slotIndex);
	std::vector<mu_uint8> BuildSelectCharacter(const ElionCharacterInfo &character,
		mu_uint32 key, mu_float direction, mu_uint8 map, mu_uint8 positionX, mu_uint8 positionY);
	std::vector<mu_uint8> BuildLogoutResponse(mu_uint8 type);

	// Request parsing from a decrypted body.
	mu_uint16 ParseCode(const mu_uint8 *data, mu_uint32 length);
	bool ParseClientAllow(const mu_uint8 *data, mu_uint32 length, std::string &version, std::string &serial);
	bool ParseLogin(const mu_uint8 *data, mu_uint32 length, std::string &username, mu_uint8 passwordHash[HASH_LENGTH]);
	bool ParseCreateCharacter(const mu_uint8 *data, mu_uint32 length, mu_uint8 &classIndex, std::string &name);
	bool ParseSlotIndex(const mu_uint8 *data, mu_uint32 length, mu_uint8 &slotIndex);
	bool ParseLogout(const mu_uint8 *data, mu_uint32 length, mu_uint8 &type);
}

#endif