#include "PacketParser.h"

#include <cstring>

uint16_t ParsePacketCode(uint8_t *buffer, uint32_t size)
{
	if (size < sizeof(MU_CLIENT_TO_SERVER_HEADER))
		return 0xFFFF;

	MU_CLIENT_TO_SERVER_HEADER *header = reinterpret_cast<MU_CLIENT_TO_SERVER_HEADER *>(buffer);
	return header->Code;
}

bool ParsePacketLogin(uint8_t *buffer, uint32_t size, CL2GS_REQUEST_LOGIN &out)
{
	if (size < sizeof(CL2GS_REQUEST_LOGIN))
		return false;

	std::memcpy(&out, buffer, sizeof(CL2GS_REQUEST_LOGIN));
	return true;
}

bool ParsePacketChat(uint8_t *buffer, uint32_t size, CL2GS_REQUEST_CHAT &out)
{
	if (size < sizeof(CL2GS_REQUEST_CHAT))
		return false;

	std::memcpy(&out, buffer, sizeof(CL2GS_REQUEST_CHAT));
	return true;
}