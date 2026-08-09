// Protocol/ElionProtocol.h
// VERSAO ATUALIZADA: ReadString + AngleToDir

#ifndef __ELION_PROTOCOL_H__
#define __ELION_PROTOCOL_H__

#pragma once

#include <cstdint>
#include <cstring>
#include <string>
#include "ElionBlowfish.h"

#pragma pack(push, 1)
struct ELION_PACKET_HEADER
{
	uint32_t Size;
	uint8_t  Buffer[1];
};
#pragma pack(pop)

#define ELION_PACKET_MINIMUM_SIZE offsetof(ELION_PACKET_HEADER, Buffer)
#define ELION_BLOWFISH_BLOCKSIZE ElionBlowfish::BytesLength

enum ELION_CL2GS_PROTOCOL : uint16_t
{
	GS2CL_PROT_CONNECTED = 0x0000,
	GS2CL_PROT_CLIENTALLOW,
	GS2CL_PROT_CLIENTDENIED,
	GS2CL_PROT_LOGIN,
	GS2CL_PROT_CHARACTERLIST,
	GS2CL_PROT_CREATECHARACTER,
	GS2CL_PROT_DELETECHARACTER,
	GS2CL_PROT_SELECTCHARACTER,
	GS2CL_PROT_LOGOUT,
	GS2CL_PROT_HEROANGLE,
	GS2CL_PROT_MOVE,
	GS2CL_PROT_OPERATE,
	GS2CL_PROT_FOLLOW,
	GS2CL_PROT_ATTACK,
	GS2CL_PROT_MAGIC,
	GS2CL_PROT_TALK,
	GS2CL_PROT_CANCEL,
	GS2CL_PROT_WEAPONSTATE,
	GS2CL_PROT_DAMAGE,
	GS2CL_PROT_SIMPLEDAMAGE,
	GS2CL_PROT_KILLPLAYER,
	GS2CL_PROT_PICKITEM,
	GS2CL_PROT_PICKGOLD,
	GS2CL_PROT_MOVEITEM,
	GS2CL_PROT_AUTOMOVEITEM,
	GS2CL_PROT_USEITEM,
	GS2CL_PROT_DROPITEM,
	GS2CL_PROT_REPAIRITEM,
	GS2CL_PROT_BUYITEM,
	GS2CL_PROT_SELLITEM,
	GS2CL_PROT_RELOADARROW,
	GS2CL_PROT_SERVERCOMMAND,
	GS2CL_PROT_MOVECOMMAND,
	GS2CL_PROT_PARTYREQUEST,
	GS2CL_PROT_PARTYANSWER,
	GS2CL_PROT_PARTYRESULT,
	GS2CL_PROT_PARTYKICK,
	GS2CL_PROT_STORAGEGOLD,
	GS2CL_PROT_STORAGELOCK,
	GS2CL_PROT_STORAGESTATE,
	GS2CL_PROT_CLOSEWINDOW,
	GS2CL_PROT_ITEMINSERT,
	GS2CL_PROT_ITEMDELETE,
	GS2CL_PROT_ITEMMODIFY,
	GS2CL_PROT_ITEMDURABILITY,
	GS2CL_PROT_ITEMMOVERESULT,
	GS2CL_PROT_SHOPLIST,
	GS2CL_PROT_TAXRATE,
	GS2CL_PROT_MIX,
	GS2CL_PROT_TRADEREQUEST,
	GS2CL_PROT_TRADEANSWER,
	GS2CL_PROT_TRADERESULT,
	GS2CL_PROT_TRADEOK,
	GS2CL_PROT_TRADEMONEY,
	GS2CL_PROT_CREATEGUILD,
	GS2CL_PROT_LEAVEGUILD,
	GS2CL_PROT_GUILDINFO,
	GS2CL_PROT_GUILDJOIN_REQUEST,
	GS2CL_PROT_GUILDJOIN_PETITION,
	GS2CL_PROT_GUILDSTATUS_CANCEL,
	GS2CL_PROT_GUILDSTATUS_GIVE,
	GS2CL_PROT_QUESTANSWER,
	GS2CL_PROT_SETATTRIBUTE,
	GS2CL_PROT_VIEWPORT_PACKAGE = 0x0050,
	GS2CL_PROT_LIVE = 0x00F0,
	GS2CL_PROT_CHAT,
	GS2CL_PROT_CHATKEY,
	GS2CL_PROT_WHISPER,
	GS2CL_PROT_WHISPERFAIL,
	GS2CL_PROT_NOTICE,
	GS2CL_PROT_INCREASESTAT,
	GS2CL_PROT_EVENTENTER,
	GS2CL_PROT_EVENTTIMER,
	GS2CL_PROT_EVENTRANK,
	GS2CL_PROT_EVENTSTATE,
	GS2CL_PROT_BLOODCASTLE,
	GS2CL_PROT_HELPERSTART,
	GS2CL_PROT_HELPERSTOP,
	GS2CL_PROT_HELPERSETTING,
};

class ElionReader
{
public:
	ElionReader(const uint8_t *buffer, uint32_t length)
		: m_buffer(buffer), m_length(length), m_offset(0) {}

	bool ReadU8(uint8_t &out)
	{
		if (m_offset + 1 > m_length) return false;
		out = m_buffer[m_offset];
		m_offset += 1;
		return true;
	}

	bool ReadU16(uint16_t &out)
	{
		if (m_offset + 2 > m_length) return false;
		std::memcpy(&out, m_buffer + m_offset, 2);
		m_offset += 2;
		return true;
	}

	bool ReadS16(int16_t &out)
	{
		uint16_t raw;
		if (!ReadU16(raw)) return false;
		out = static_cast<int16_t>(raw);
		return true;
	}

	bool ReadFloat(float &out)
	{
		if (m_offset + 4 > m_length) return false;
		std::memcpy(&out, m_buffer + m_offset, 4);
		m_offset += 4;
		return true;
	}

	bool ReadString(std::string &out, uint16_t limit = 65535)
	{
		uint16_t len = 0;
		if (!ReadU16(len)) return false;
		if (len > limit) return false;
		if (m_offset + len > m_length) return false;
		out.assign(reinterpret_cast<const char*>(m_buffer + m_offset), len);
		m_offset += len;
		return true;
	}

	bool ReadCString(char *out, size_t maxLen)
	{
		size_t start = m_offset;
		while (m_offset < m_length && m_buffer[m_offset] != 0)
			++m_offset;
		if (m_offset >= m_length) return false;
		size_t len = m_offset - start;
		if (len >= maxLen) len = maxLen - 1;
		std::memcpy(out, m_buffer + start, len);
		out[len] = 0;
		++m_offset;
		return true;
	}

	uint32_t Remaining() const { return m_length - m_offset; }
	uint32_t Offset() const { return m_offset; }

private:
	const uint8_t *m_buffer;
	uint32_t m_length;
	uint32_t m_offset;
};

inline bool ElionDecrypt(uint8_t *buffer, uint32_t length)
{
	if (length == 0 || length % ELION_BLOWFISH_BLOCKSIZE != 0)
		return false;
	static const ElionBlowfish s_cipher(ELION_GAMESERVER_KEY, ElionBlowfish::KeyLength);
	s_cipher.Decode(buffer, buffer, length);
	return true;
}

inline void ElionEncrypt(uint8_t *buffer, uint32_t length)
{
	static const ElionBlowfish s_cipher(ELION_GAMESERVER_KEY, ElionBlowfish::KeyLength);
	s_cipher.Encode(buffer, buffer, length);
}

inline uint8_t AngleToDir(float angle)
{
	int dir = static_cast<int>((angle + 22.5f) / 45.0f) & 0x07;
	return static_cast<uint8_t>(dir);
}

#endif