#ifndef __ELION_PACKET_PARSER_H__
#define __ELION_PACKET_PARSER_H__

#pragma once

#include <cstdint>
#include "ElionProtocol.h"
#include "ElionPackets.h"

uint16_t ParsePacketCode(uint8_t *buffer, uint32_t size);
bool ParsePacketLogin(uint8_t *buffer, uint32_t size, CL2GS_REQUEST_LOGIN &out);
bool ParsePacketChat(uint8_t *buffer, uint32_t size, CL2GS_REQUEST_CHAT &out);

#endif