📁 GUIA DE MIGRAÇÃO - ElionMU Project
SEUS DIRETÓRIOS
plain
G:\Elion\
├── 123123\          ← Cliente Elion (PRONTO)
├── 345345\          ← Servidor MGM (PRONTO)
└── 000000\          ← NOVO: Server Elion Adapter (CRIAR)
PASSO 1: CRIAR A ESTRUTURA DO 000000
Dentro de G:\Elion\000000\, criar:
plain
G:\Elion\000000\
├── 📁 Protocol\
│   ├── ElionProtocol.h
│   ├── ElionPackets.h
│   └── PacketParser.cpp
├── 📁 GameServerAdapter\
│   ├── Main.cpp
│   ├── ElionGameServer.h
│   └── ElionGameServer.cpp
└── CMakeLists.txt
CMD:
cmd
cd G:\Elion
mkdir 000000\Protocol
mkdir 000000\GameServerAdapter
PASSO 2: ARQUIVOS DE REFERÊNCIA (NÃO COPIAR, SÓ OLHAR)
Do Cliente Elion (G:\Elion\123123\)
Table
Arquivo	O que fazer
123123\ClientSource\Shared\cltogs_protocol.h	COPIAR O ENUM → ElionProtocol.h
123123\ClientSource\Shared\cltogs_chat.h	Ver protocolos de chat
123123\ClientSource\Shared\cltogs_guild.h	Ver protocolos de guilda
123123\ClientSource\Shared\cltogs_party.h	Ver protocolos de party
123123\ClientSource\Shared\cltogs_trade.h	Ver protocolos de trade
123123\ClientSource\ElionBase\gs_receive.cpp	Ver como cliente RECEBE (switch/case)
123123\ClientSource\ElionBase\gs_protocol.cpp	Ver como cliente ENVIA
Do Servidor MGM (G:\Elion\345345\)
Table
Arquivo	O que fazer
345345\GameServer\GameServer.cpp	Referência para Main.cpp
345345\GameServer\GameMain.h/.cpp	Referência para inicialização
345345\GameServer\SocketManager.h/.cpp	Referência para sockets
345345\GameServer\User.h/.cpp	Referência para classe jogador
345345\GameServer\Map.h/.cpp	Referência para mapas
345345\GameServer\Monster.h/.cpp	Referência para monstros
345345\GameServer\Item.h/.cpp	Referência para itens
345345\GameServer\Attack.h/.cpp	Referência para combate
PASSO 3: ARQUIVOS PARA CRIAR NO 000000
📄 000000/Protocol/ElionProtocol.h
COPIAR de: G:\Elion\123123\ClientSource\Shared\cltogs_protocol.h
Abra o arquivo cltogs_protocol.h, copie o enum inteiro e cole aqui:
cpp
#pragma once
#include <cstdint>

enum ELION_PROTOCOL : uint16_t
{
    // COPIAR TUDO do cltogs_protocol.h
    // Exemplo:
    GS2CL_PROT_CONNECTED = 0x0000,
    GS2CL_PROT_CLIENTALLOW,
    GS2CL_PROT_CLIENTDENIED,
    GS2CL_PROT_LOGIN,
    GS2CL_PROT_CHARACTERLIST,
    // ... (todos os 128 protocolos)
};
📄 000000/Protocol/ElionPackets.h
CRIAR structs baseadas nos protocolos do cliente.
cpp
#pragma once
#include <cstdint>
#include "ElionProtocol.h"

#pragma pack(push, 1)

struct MU_CLIENT_TO_SERVER_HEADER
{
    uint16_t Code;  // ELION_PROTOCOL value
};

// Cliente → Servidor
struct CL2GS_REQUEST_LOGIN
{
    MU_CLIENT_TO_SERVER_HEADER Header;
    char Account[10];
    char Password[20];
};

struct CL2GS_REQUEST_MOVE
{
    MU_CLIENT_TO_SERVER_HEADER Header;
    uint8_t PositionX;
    uint8_t PositionY;
    uint8_t TargetX;
    uint8_t TargetY;
    uint8_t Path[8];
};

// Servidor → Cliente
struct GS2CL_RESPONSE_CONNECTED
{
    MU_CLIENT_TO_SERVER_HEADER Header;
    uint16_t Result;
};

struct GS2CL_RESPONSE_LOGIN
{
    MU_CLIENT_TO_SERVER_HEADER Header;
    uint8_t Result;
};

#pragma pack(pop)
📄 000000/Protocol/PacketParser.cpp
cpp
#include "ElionProtocol.h"
#include "ElionPackets.h"

uint16_t ParsePacketCode(uint8_t* buffer, uint32_t size)
{
    if (size < sizeof(MU_CLIENT_TO_SERVER_HEADER))
        return 0xFFFF;
    
    MU_CLIENT_TO_SERVER_HEADER* header = (MU_CLIENT_TO_SERVER_HEADER*)buffer;
    return header->Code;
}
📄 000000/GameServerAdapter/Main.cpp
cpp
#include <winsock2.h>
#include <windows.h>
#include <iostream>
#include "ElionGameServer.h"

#pragma comment(lib, "ws2_32.lib")

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
    
    ElionGameServer server;
    if (server.Start(30000))
    {
        std::cout << "Elion GameServer started on port 30000" << std::endl;
        server.AcceptClients();
    }
    
    WSACleanup();
    return 0;
}
📄 000000/GameServerAdapter/ElionGameServer.h
cpp
#pragma once
#include <winsock2.h>
#include <vector>
#include <mutex>

class ElionGameServer
{
public:
    bool Start(uint16_t port);
    void Stop();
    void AcceptClients();
    void HandleClient(SOCKET clientSocket);
    void ProcessPacket(SOCKET client, uint8_t* buffer, int size);
    void SendPacket(SOCKET client, uint8_t* buffer, int size);
    void Broadcast(uint8_t* buffer, int size, SOCKET exclude);
    
private:
    SOCKET m_listenSocket;
    std::vector<SOCKET> m_clients;
    std::mutex m_mutex;
    bool m_running;
};
📄 000000/CMakeLists.txt
cmake
cmake_minimum_required(VERSION 3.10)
project(ElionGameServer)

set(CMAKE_CXX_STANDARD 14)

add_executable(ElionGameServer
    GameServerAdapter/Main.cpp
    GameServerAdapter/ElionGameServer.cpp
    Protocol/PacketParser.cpp
)

target_include_directories(ElionGameServer PRIVATE
    ${CMAKE_SOURCE_DIR}/Protocol
    ${CMAKE_SOURCE_DIR}/GameServerAdapter
)

if(WIN32)
    target_link_libraries(ElionGameServer ws2_32)
endif()
RESUMO VISUAL
plain
G:\Elion\
│
├── 123123\              ← CLIENTE (PRONTO, NÃO MEXER)
│   └── ClientSource\Shared\cltogs_protocol.h
│       → COPIAR enum → 000000\Protocol\ElionProtocol.h
│
├── 345345\              ← SERVIDOR MGM (PRONTO, NÃO MEXER)
│   └── GameServer\
│       → OLHAR para referência de código
│
└── 000000\              ← NOVO (CRIAR AGORA)
    ├── Protocol\
    │   ├── ElionProtocol.h      ← CRIAR (copiar enum do 123123)
    │   ├── ElionPackets.h       ← CRIAR (structs)
    │   └── PacketParser.cpp     ← CRIAR (parser)
    ├── GameServerAdapter\
    │   ├── Main.cpp             ← CRIAR (entry point)
    │   ├── ElionGameServer.h    ← CRIAR (classe)
    │   └── ElionGameServer.cpp  ← CRIAR (implementação)
    └── CMakeLists.txt           ← CRIAR (build)
