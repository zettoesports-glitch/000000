#ifndef __ELION_PACKETS_H__
#define __ELION_PACKETS_H__

#pragma once

#include <cstdint>
#include "ElionProtocol.h"

#pragma pack(push, 1)

// Client<->Server header: 2-byte protocol code
struct MU_CLIENT_TO_SERVER_HEADER
{
	mu_uint16 Code;
};

struct MU_SERVER_TO_CLIENT_HEADER
{
	mu_uint16 Code;
};

// Cliente → Servidor
struct CL2GS_REQUEST_CLIENTALLOW
{
	MU_CLIENT_TO_SERVER_HEADER Header;
	mu_uint8 Version[10];
	mu_uint8 Serial[128];
};

struct CL2GS_REQUEST_LOGIN
{
	MU_CLIENT_TO_SERVER_HEADER Header;
	mu_uint8 Username[ACCOUNT_MAXIMUM];
	mu_uint8 PasswordHash[HASH_LENGTH];
};

struct CL2GS_REQUEST_CHARACTERLIST
{
	MU_CLIENT_TO_SERVER_HEADER Header;
};

struct CL2GS_REQUEST_CREATECHARACTER
{
	MU_CLIENT_TO_SERVER_HEADER Header;
	mu_uint8 Class;
	mu_uint8 CharacterName[CHARACTER_MAXIMUM];
};

struct CL2GS_REQUEST_DELETECHARACTER
{
	MU_CLIENT_TO_SERVER_HEADER Header;
	mu_uint8 SlotIndex;
};

struct CL2GS_REQUEST_SELECTCHARACTER
{
	MU_CLIENT_TO_SERVER_HEADER Header;
	mu_uint8 SlotIndex;
};

struct CL2GS_REQUEST_LOGOUT
{
	MU_CLIENT_TO_SERVER_HEADER Header;
	mu_uint8 Type;
};

struct CL2GS_REQUEST_MOVE
{
	MU_CLIENT_TO_SERVER_HEADER Header;
	mu_uint8 X;
	mu_uint8 Y;
};

struct CL2GS_REQUEST_HEROANGLE
{
	MU_CLIENT_TO_SERVER_HEADER Header;
	mu_float Angle;
};

struct CL2GS_REQUEST_ATTACK
{
	MU_CLIENT_TO_SERVER_HEADER Header;
	mu_int16 Key;
};

struct CL2GS_REQUEST_CHAT
{
	MU_CLIENT_TO_SERVER_HEADER Header;
	mu_uint8 Message[MAX_CHAT_SIZE];
};

struct CL2GS_REQUEST_WHISPER
{
	MU_CLIENT_TO_SERVER_HEADER Header;
	mu_uint8 Name[CHARACTER_MAXIMUM];
	mu_uint8 Message[MAX_CHAT_SIZE];
};

struct CL2GS_LIVE
{
	MU_CLIENT_TO_SERVER_HEADER Header;
};

// Servidor → Cliente
struct GS2CL_RECEIVE_CONNECT
{
	MU_SERVER_TO_CLIENT_HEADER Header;
	mu_uint16 Slot;
	mu_uint32 PasswordSecret;
};

struct GS2CL_RESPONSE_LOGIN
{
	MU_SERVER_TO_CLIENT_HEADER Header;
	mu_uint8 Response;
};

struct GS2CL_RESPONSE_CHARACTERLIST
{
	MU_SERVER_TO_CLIENT_HEADER Header;
	mu_uint32 CharactersCount;
};

struct GS2CL_RESPONSE_LOGOUT
{
	MU_SERVER_TO_CLIENT_HEADER Header;
	mu_uint8 Type;
};

struct GS2CL_RECEIVE_CHAT
{
	MU_SERVER_TO_CLIENT_HEADER Header;
	mu_int16 Key;
	mu_uint8 Name[CHARACTER_MAXIMUM];
	mu_uint8 Message[MAX_CHAT_SIZE];
};

struct GS2CL_RECEIVE_WHISPER
{
	MU_SERVER_TO_CLIENT_HEADER Header;
	mu_uint8 Name[CHARACTER_MAXIMUM];
	mu_uint8 Message[MAX_CHAT_SIZE];
};

struct GS2CL_RECEIVE_NOTICE
{
	MU_SERVER_TO_CLIENT_HEADER Header;
	mu_uint8 Type;
	mu_uint8 Count;
	mu_uint16 Delay;
	mu_uint32 Color;
	mu_uint8 Speed;
	mu_uint8 Message[MAX_CHAT_SIZE];
};

#pragma pack(pop)

#endif