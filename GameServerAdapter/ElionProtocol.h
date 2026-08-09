// ElionProtocol.h
// 03-Server-Elion-Adapter/Protocol/ElionProtocol.h
//
// Define o formato de pacote do cliente Elion (Client<->GameServer) do jeito
// que ele realmente trafega no socket, e um pequeno leitor binario que NAO
// depende do codigo do cliente (MUParseHelper), so para o adapter poder
// decodificar puro BYTE*/tamanho vindos do SocketManager do MGM.
//
// Baseado em:
//   123123 (Client Elion)  -> ClientSource/Shared/shared_protocol.h
//                             ClientSource/Shared/cltogs_protocol.h
//                             ClientSource/Shared/shared_encryption.h
//                             ClientSource/ElionBase/gs_networkpacket.cpp
//
// IMPORTANTE (leia antes de codar o resto):
// --------------------------------------------------------------------------
// 1) FRAMING: cada pacote Elion comeca com um header de 4 bytes:
//        struct MU_PACKET_HEADER { mu_uint32 Size; mu_uint8 Buffer[1]; };
//    ou seja, os 4 primeiros bytes sao o TAMANHO TOTAL do pacote (nao um
//    BYTE type/size como no MU classico C1/C2/C3/C4). PACKET_MINIMUM_SIZE
//    (offsetof(MU_PACKET_HEADER, Buffer)) = 4.
//
// 2) CRIPTOGRAFIA: o payload (tudo depois desses 4 bytes) e cifrado com
//    Blowfish ECB, blocos de 8 bytes (ver shared_encryption.h:
//    CTS_ENCRYPTION_BLOCKSIZE/KEYSIZE = MUBlowfish::BytesLength/KeyLength).
//    RESOLVIDO: a chave e FIXA (nao ha handshake por sessao) e esta
//    hardcoded no proprio cliente, em
//    ClientSource/ElionBase/gs_networkobject.cpp (g_GameServerKey, 56
//    bytes) - a mesma chave e usada pro ConnectServer (g_ConnectServerKey
//    em cs_networkobject.cpp e byte-a-byte identica). Implementei o
//    algoritmo padrao do Blowfish em ElionBlowfish.h usando essa chave e
//    validei o resultado contra uma implementacao de referencia
//    (pycryptodome) com o mesmo texto simples - bateu byte a byte.
//    Um g_GameServerIV de 8 bytes tambem existe no client mas nunca e
//    passado pro construtor do MUBlowfish nem usado nas chamadas de
//    Encode/Decode que encontrei - aparenta ser resto de uma versao
//    anterior (CBC). Se, ao testar contra pacotes capturados de verdade,
//    o decode nao bater, o IV e o primeiro lugar pra checar - pode
//    significar que existe uma variante CBC em algum outro caminho de
//    codigo que eu nao vi neste dump do repositorio.
//
// 3) Depois de descriptografado, o payload comeca com:
//        mu_uint16 Code;   // == CL2GS_PROTOCOL (ver enum abaixo)
//    seguido dos campos especificos do pacote, serializados por um parser
//    proprio (MUParseHelper) que NAO e um memcpy direto de struct: strings
//    tem prefixo de tamanho (WriteString<limit>/ReadString<limit>) e nem
//    todo campo e POD simples. Pacotes com apenas campos POD (X/Y, floats,
//    Key int16 etc.) SAO seguros de ler com um cursor sequencial simples
//    (ver ElionReader abaixo); pacotes com string (LOGIN, CHAT, WHISPER,
//    CREATECHARACTER) precisam ler o prefixo de tamanho primeiro.
//
// 4) Isso e so o sentido Client->GameServer (requests). O sentido
//    GameServer->Client (respostas, viewport, stats, etc.) usa outro
//    conjunto de opcodes/classes (GS2CL_*) e PRECISA do mesmo tratamento
//    inverso (montar o pacote no formato Elion + recriptografar) antes de
//    mandar pro socket do cliente. Esse arquivo cobre so a leitura de
//    requests; a escrita de respostas fica pra ElionResponseBuilder
//    (ainda nao criado) quando a FASE 2 chegar em CHARACTERLIST/LOGIN.

#ifndef __ELION_PROTOCOL_H__
#define __ELION_PROTOCOL_H__

#pragma once

#include <cstdint>
#include <cstring>

#include "ElionBlowfish.h"

// --------------------------------------------------------------------------
// Framing (identico ao MU_PACKET_HEADER do client)
// --------------------------------------------------------------------------
#pragma pack(push, 1)
struct ELION_PACKET_HEADER
{
    uint32_t Size;   // tamanho total do pacote (header incluido)
    uint8_t  Buffer[1];
};
#pragma pack(pop)

#define ELION_PACKET_MINIMUM_SIZE offsetof(ELION_PACKET_HEADER, Buffer) // = 4
#define ELION_BLOWFISH_BLOCKSIZE ElionBlowfish::BytesLength // = 8

// --------------------------------------------------------------------------
// Opcodes Client -> GameServer (copiado 1:1 de cltogs_protocol.h,
// enum CL2GS_PROTOCOL). NAO reordenar - os valores sao a posicao no enum.
// --------------------------------------------------------------------------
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

    // Acoes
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

// --------------------------------------------------------------------------
// Leitor sequencial simples para os campos POD dos pacotes Elion.
// Cobre os casos usados no PacketTranslator.cpp (MOVE, ATTACK, HEROANGLE,
// CHAT). Ainda NAO implementa o formato de string com prefixo de tamanho
// usado por LOGIN/CREATECHARACTER - fica como TODO da Fase 2.
// --------------------------------------------------------------------------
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

    // TODO (Fase 2): implementar leitura de string prefixada (LOGIN,
    // CHAT/WHISPER usam mu_string) assim que o formato do MUParseHelper
    // for confirmado no client (WriteString<limit> - verificar se o
    // prefixo e uint16 de tamanho ou string fixa com terminador nulo).
    // bool ReadString(char *out, size_t limit);

    uint32_t Remaining() const { return m_length - m_offset; }

private:
    const uint8_t *m_buffer;
    uint32_t m_length;
    uint32_t m_offset;
};

// Decodifica em lugar (in-place), igual o client faz em Encode(buffer,
// buffer, size). 'length' deve ser multiplo de 8 - se nao for, o pacote
// esta truncado/corrompido e deve ser descartado ANTES de chamar isto
// (nao tente decodificar o resto, um bloco incompleto nao decodifica pra
// nada util em ECB).
inline bool ElionDecrypt(uint8_t *buffer, uint32_t length)
{
    if (length == 0 || length % ELION_BLOWFISH_BLOCKSIZE != 0)
        return false;

    static const ElionBlowfish s_cipher(ELION_GAMESERVER_KEY, ElionBlowfish::KeyLength);
    s_cipher.Decode(buffer, buffer, length);
    return true;
}

// Inverso, pra quando o adapter precisar montar respostas (GS2CL_*) no
// formato Elion antes de mandar pro socket do cliente - ainda nao
// consumido em nenhum lugar (isso e trabalho da Fase 2, respostas de
// LOGIN/CHARACTERLIST), mas ja deixo pronto porque e a mesma chave.
inline void ElionEncrypt(uint8_t *buffer, uint32_t length)
{
    static const ElionBlowfish s_cipher(ELION_GAMESERVER_KEY, ElionBlowfish::KeyLength);
    s_cipher.Encode(buffer, buffer, length);
}

#endif // __ELION_PROTOCOL_H__
