#include "PacketParser.h"

#include <cstring>

namespace ElionPackets
{

Writer::Writer()
{
}

void Writer::WriteU16(mu_uint16 value)
{
	m_data.push_back(static_cast<mu_uint8>(value & 0xFF));
	m_data.push_back(static_cast<mu_uint8>((value >> 8) & 0xFF));
}

void Writer::WriteU32(mu_uint32 value)
{
	m_data.push_back(static_cast<mu_uint8>(value & 0xFF));
	m_data.push_back(static_cast<mu_uint8>((value >> 8) & 0xFF));
	m_data.push_back(static_cast<mu_uint8>((value >> 16) & 0xFF));
	m_data.push_back(static_cast<mu_uint8>((value >> 24) & 0xFF));
}

void Writer::WriteBytes(const mu_uint8 *data, mu_uint32 length)
{
	m_data.insert(m_data.end(), data, data + length);
}

void Writer::WriteString(const std::string &value)
{
	mu_uint32 textSize = static_cast<mu_uint32>(value.size());
	WriteU32(textSize);
	if (textSize > 0)
	{
		WriteBytes(reinterpret_cast<const mu_uint8 *>(value.data()), textSize);
	}
}

void Writer::WriteCharset(const ElionCharset &value)
{
	mu_uint16 d16[2];
	mu_uint8 d8[1];

	d16[0] = (mu_uint16)((mu_uint8)(value.Enabled ? 1 : 0) |
		((value.Type & 0xF) << 1) |
		((value.Index & 0x1FF) << 5));
	d16[1] = (mu_uint16)((value.Level & 0xF) |
		((value.ExcOption & 0xFF) << 4));
	d8[0] = value.SetOption;

	m_data.push_back(static_cast<mu_uint8>(d16[0] & 0xFF));
	m_data.push_back(static_cast<mu_uint8>((d16[0] >> 8) & 0xFF));
	m_data.push_back(static_cast<mu_uint8>(d16[1] & 0xFF));
	m_data.push_back(static_cast<mu_uint8>((d16[1] >> 8) & 0xFF));
	m_data.push_back(d8[0]);
}

void Writer::WriteCharsetDefault()
{
	for (mu_uint32 n = 0; n < 5; ++n)
	{
		m_data.push_back(0);
	}
}

Reader::Reader(const mu_uint8 *data, mu_uint32 length)
	: m_data(data)
	, m_length(length)
	, m_offset(0)
{
}

bool Reader::ReadU8(mu_uint8 &value)
{
	if (m_length - m_offset < 1)
	{
		return false;
	}
	value = m_data[m_offset];
	m_offset += 1;
	return true;
}

bool Reader::ReadU16(mu_uint16 &value)
{
	if (m_length - m_offset < 2)
	{
		return false;
	}
	value = static_cast<mu_uint16>(m_data[m_offset]) |
		(static_cast<mu_uint16>(m_data[m_offset + 1]) << 8);
	m_offset += 2;
	return true;
}

bool Reader::ReadU32(mu_uint32 &value)
{
	if (m_length - m_offset < 4)
	{
		return false;
	}
	value = static_cast<mu_uint32>(m_data[m_offset]) |
		(static_cast<mu_uint32>(m_data[m_offset + 1]) << 8) |
		(static_cast<mu_uint32>(m_data[m_offset + 2]) << 16) |
		(static_cast<mu_uint32>(m_data[m_offset + 3]) << 24);
	m_offset += 4;
	return true;
}

bool Reader::ReadBytes(mu_uint8 *out, mu_uint32 length)
{
	if (m_length - m_offset < length)
	{
		return false;
	}
	std::memcpy(out, m_data + m_offset, length);
	m_offset += length;
	return true;
}

bool Reader::ReadString(std::string &out, mu_uint32 limit)
{
	mu_uint32 textSize = 0;
	if (!ReadU32(textSize))
	{
		return false;
	}
	if (textSize > limit * 4)
	{
		return false;
	}
	out.assign(reinterpret_cast<const char *>(m_data + m_offset), textSize);
	m_offset += textSize;
	return true;
}

mu_uint16 ParseCode(const mu_uint8 *data, mu_uint32 length)
{
	if (length < 2)
	{
		return 0xFFFF;
	}
	Reader r(data, length);
	mu_uint16 code = 0;
	r.ReadU16(code);
	return code;
}

std::vector<mu_uint8> BuildConnect(mu_uint16 slot, mu_uint32 passwordSecret)
{
	Writer w;
	w.WriteU16(GS2CL_PROT_CONNECTED);
	w.WriteU16(slot);
	w.WriteU32(passwordSecret);
	return w.Data();
}

std::vector<mu_uint8> BuildLoginResponse(mu_uint8 response)
{
	Writer w;
	w.WriteU16(GS2CL_PROT_LOGIN);
	w.WriteBytes(&response, 1);
	return w.Data();
}

// Per-character entry header used by the character list:
// CHARACTER_DATA_HEADER (non-packed, natural alignment).
// Layout (12 bytes): SlotIndex,Class,SubClass,ControlCode,PkLevel, 1 pad, GuildStatus,Level,DarkRavenLevel
static void WriteListCharacterHeader(Writer &w, const ElionCharacterInfo &ch)
{
	w.WriteBytes(&ch.SlotIndex, 1);
	w.WriteBytes(&ch.Class, 1);
	w.WriteBytes(&ch.SubClass, 1);
	w.WriteBytes(&ch.ControlCode, 1);
	w.WriteBytes(&ch.PkLevel, 1);
	mu_uint8 pad = 0;
	w.WriteBytes(&pad, 1);
	w.WriteBytes(reinterpret_cast<const mu_uint8 *>(&ch.GuildStatus), sizeof(ch.GuildStatus));
	w.WriteBytes(reinterpret_cast<const mu_uint8 *>(&ch.Level), sizeof(ch.Level));
	w.WriteBytes(reinterpret_cast<const mu_uint8 *>(&ch.DarkRavenLevel), sizeof(ch.DarkRavenLevel));
}

std::vector<mu_uint8> BuildCharacterList(const ElionCharacterInfo *characters, mu_uint32 count)
{
	Writer w;
	if (count > MAX_CHARACTERLIST_COUNT)
	{
		count = MAX_CHARACTERLIST_COUNT;
	}

	w.WriteU16(GS2CL_PROT_CHARACTERLIST);

	mu_uint8 enabled[GAME_MAX_CLASS];
	std::memset(enabled, 1, sizeof(enabled));
	w.WriteBytes(enabled, GAME_MAX_CLASS);

	w.WriteU32(count);

	for (mu_uint32 n = 0; n < count; ++n)
	{
		const ElionCharacterInfo &ch = characters[n];

		WriteListCharacterHeader(w, ch);

		for (mu_uint32 e = 0; e < GAME_MAX_EQUIPMENT; ++e)
		{
			w.WriteCharsetDefault();
		}

		w.WriteString(ch.Name);
	}

	return w.Data();
}

std::vector<mu_uint8> BuildCreateCharacter(const ElionCharacterInfo &character)
{
	Writer w;
	w.WriteU16(GS2CL_PROT_CREATECHARACTER);

	// Packed GS2CL_RESPONSE_CREATECHARACTER_HEADER (18 bytes)
	w.WriteBytes(&character.ResponseCode, 1);
	w.WriteBytes(&character.SlotIndex, 1);
	w.WriteBytes(&character.Class, 1);
	w.WriteBytes(&character.SubClass, 1);
	w.WriteBytes(&character.ControlCode, 1);
	w.WriteBytes(&character.PkLevel, 1);
	w.WriteBytes(reinterpret_cast<const mu_uint8 *>(&character.GuildStatus), sizeof(character.GuildStatus));
	w.WriteBytes(reinterpret_cast<const mu_uint8 *>(&character.Level), sizeof(character.Level));
	w.WriteBytes(reinterpret_cast<const mu_uint8 *>(&character.DarkRavenLevel), sizeof(character.DarkRavenLevel));

	mu_uint8 enabled[GAME_MAX_CLASS];
	std::memset(enabled, 1, sizeof(enabled));
	w.WriteBytes(enabled, GAME_MAX_CLASS);

	for (mu_uint32 e = 0; e < GAME_MAX_EQUIPMENT; ++e)
	{
		w.WriteCharsetDefault();
	}

	w.WriteString(character.Name);

	return w.Data();
}

std::vector<mu_uint8> BuildDeleteCharacter(mu_uint8 responseCode, mu_uint8 slotIndex)
{
	Writer w;
	w.WriteU16(GS2CL_PROT_DELETECHARACTER);
	w.WriteBytes(&responseCode, 1);
	w.WriteBytes(&slotIndex, 1);
	return w.Data();
}

std::vector<mu_uint8> BuildSelectCharacter(const ElionCharacterInfo &character,
	mu_uint32 key, mu_float direction, mu_uint8 map, mu_uint8 positionX, mu_uint8 positionY)
{
	Writer w;
	w.WriteU16(GS2CL_PROT_SELECTCHARACTER);

	// Packed GS2CL_RESPONSE_SELECTCHARACTER_HEADER (17 bytes)
	w.WriteU32(key);
	w.WriteBytes(reinterpret_cast<const mu_uint8 *>(&direction), sizeof(direction));
	w.WriteBytes(reinterpret_cast<const mu_uint8 *>(&character.GuildStatus), sizeof(character.GuildStatus));
	w.WriteBytes(&character.Class, 1);
	w.WriteBytes(&character.SubClass, 1);
	w.WriteBytes(&character.PkLevel, 1);
	w.WriteBytes(&map, 1);
	w.WriteBytes(&positionX, 1);
	w.WriteBytes(&positionY, 1);
	w.WriteBytes(&character.ControlCode, 1);

	w.WriteString(character.Name);

	// HelperSetting.Hunting: fixed-size zeroed struct (MSVC default alignment = 104 bytes)
	mu_uint8 hunting[104];
	std::memset(hunting, 0, sizeof(hunting));
	w.WriteBytes(hunting, sizeof(hunting));

	// HELPER_OBTAININGSETTING base (9 bytes) + empty ExtraItems vector (u32 0)
	mu_uint8 obtaining[9];
	std::memset(obtaining, 0, sizeof(obtaining));
	w.WriteBytes(obtaining, sizeof(obtaining));

	w.WriteU32(0);

	return w.Data();
}

std::vector<mu_uint8> BuildLogoutResponse(mu_uint8 type)
{
	Writer w;
	w.WriteU16(GS2CL_PROT_LOGOUT);
	w.WriteBytes(&type, 1);
	return w.Data();
}

bool ParseClientAllow(const mu_uint8 *data, mu_uint32 length, std::string &version, std::string &serial)
{
	Reader r(data, length);
	mu_uint16 code = 0;
	if (!r.ReadU16(code))
	{
		return false;
	}
	if (!r.ReadString(version, 10))
	{
		return false;
	}
	if (!r.ReadString(serial, 128))
	{
		return false;
	}
	return true;
}

bool ParseLogin(const mu_uint8 *data, mu_uint32 length, std::string &username, mu_uint8 passwordHash[HASH_LENGTH])
{
	Reader r(data, length);
	mu_uint16 code = 0;
	if (!r.ReadU16(code))
	{
		return false;
	}
	if (!r.ReadString(username, ACCOUNT_MAXIMUM))
	{
		return false;
	}
	if (!r.ReadBytes(passwordHash, HASH_LENGTH))
	{
		return false;
	}
	return true;
}

bool ParseCreateCharacter(const mu_uint8 *data, mu_uint32 length, mu_uint8 &classIndex, std::string &name)
{
	Reader r(data, length);
	mu_uint16 code = 0;
	if (!r.ReadU16(code))
	{
		return false;
	}
	if (!r.ReadU8(classIndex))
	{
		return false;
	}
	if (!r.ReadString(name, CHARACTER_MAXIMUM))
	{
		return false;
	}
	return true;
}

bool ParseSlotIndex(const mu_uint8 *data, mu_uint32 length, mu_uint8 &slotIndex)
{
	Reader r(data, length);
	mu_uint16 code = 0;
	if (!r.ReadU16(code))
	{
		return false;
	}
	if (!r.ReadU8(slotIndex))
	{
		return false;
	}
	return true;
}

bool ParseLogout(const mu_uint8 *data, mu_uint32 length, mu_uint8 &type)
{
	Reader r(data, length);
	mu_uint16 code = 0;
	if (!r.ReadU16(code))
	{
		return false;
	}
	if (!r.ReadU8(type))
	{
		return false;
	}
	return true;
}

} // namespace ElionPackets