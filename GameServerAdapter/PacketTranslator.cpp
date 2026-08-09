// PacketTranslator.cpp
// 03-Server-Elion-Adapter/Protocol/PacketTranslator.cpp
//
// Ponto de entrada unico: o SocketManager do adapter chama
// ElionPacketTranslator::OnClientPacket() pra cada pacote Elion recebido
// (ja framed e, quando o Blowfish estiver implementado, ja descriptografado).
// A funcao decodifica o opcode e os campos, monta a struct PMSG_* que o
// GameServer do MGM ja sabe processar, e chama a MESMA logica de jogo que
// o MGM usaria se tivesse recebido o pacote no formato classico dele -
// ou seja, NAO reescrevemos gMove/gAttack/etc., so alimentamos eles com
// dados vindos de outro formato de pacote.
//
// So tem 4 opcodes ligados de verdade aqui (MOVE, ATTACK, HEROANGLE, CHAT)
// pra servir de exemplo de padrao pra Fase 3 do cronograma. Os outros ~120
// opcodes seguem o mesmo molde: decodificar com ElionReader -> preencher
// PMSG_* -> chamar o handler existente do MGM.
//
// Pre-requisitos ainda nao resolvidos (ver ElionProtocol.h):
//   - Blowfish (ElionDecrypt real) tem que estar funcionando antes de
//     qualquer coisa aqui rodar em pacotes de verdade.
//   - GetIndexFromSession() abaixo e um placeholder: o adapter precisa de
//     um jeito de ir de "conexao/sessao Elion" -> aIndex do gObj[] do MGM.
//     Isso e trabalho do ElionUserManager (03-Server-Elion-Adapter/
//     GameServerAdapter/ElionUserManager.cpp) na Fase 2 - login/character
//     select sao os primeiros pacotes que precisam desse mapeamento.

#include "ElionProtocol.h"

// Includes do MGM Base (02-Server-MGM-Base/GameServer) - structs e
// assinaturas conferidas em Protocol.h / Attack.h do repositorio 345345.
#include "Protocol.h"
#include "Attack.h"

extern OBJ gObj[]; // array de objetos do MGM (jogadores/monstros/npcs)
extern void CGPositionRecv(PMSG_POSITION_RECV *lpMsg, int aIndex);
extern void CGChatRecv(PMSG_CHAT_RECV *lpMsg, int aIndex);
// gAttack.CGAttackRecv ja vem declarado via Attack.h (classe CAttack)
extern class CAttack gAttack;

namespace ElionPacketTranslator
{
    // TODO (Fase 2 - ElionUserManager): trocar por lookup real
    // sessao Elion -> aIndex. Por enquanto so existe pra este arquivo
    // compilar isolado como exemplo.
    static int GetIndexFromSession(void * /*session*/)
    {
        return -1;
    }

    // --------------------------------------------------------------
    // GS2CL_PROT_MOVE  ==  CL2GS_REQUEST_MOVE_DATA { uint8 X; uint8 Y; }
    // Mapeia 1:1 com PMSG_POSITION_RECV { header; BYTE x; BYTE y; } -
    // e o caso mais simples de todos, sem nenhuma diferenca semantica.
    // --------------------------------------------------------------
    static void HandleMove(void *session, const uint8_t *payload, uint32_t length)
    {
        int aIndex = GetIndexFromSession(session);
        if (aIndex < 0) return;

        ElionReader reader(payload, length);

        uint8_t x, y;
        if (!reader.ReadU8(x) || !reader.ReadU8(y))
            return; // pacote corrompido/truncado

        PMSG_POSITION_RECV msg;
        msg.header.set(PROTOCOL_CODE3, sizeof(msg)); // mesmo header que o MGM espera
        msg.x = x;
        msg.y = y;

        CGPositionRecv(&msg, aIndex);
    }

    // --------------------------------------------------------------
    // GS2CL_PROT_ATTACK  ==  CL2GS_REQUEST_ATTACK_DATA { int16 Key; }
    //
    // ATENCAO - mismatch semantico real, nao e so plumbing:
    // o client Elion manda so o Key (indice do alvo). O PMSG_ATTACK_RECV
    // do MGM espera TAMBEM 'action' (tipo de golpe) e 'dir' (direcao 0-7).
    // O client classico manda os 3 juntos no mesmo pacote; o Elion separa
    // a direcao no pacote HEROANGLE (enviado antes, de forma assincrona) e
    // aparentemente nao expõe o "action" da mesma forma (a definir - dá
    // pra checar em mu_attack*.cpp do client se existe combo/skill id
    // embutido em Key ou se e sempre ataque basico).
    //
    // Solucao usada aqui: manter o ultimo HEROANGLE recebido por sessao
    // (cache no adapter, nao no MGM) e usar como 'dir' na hora do ataque.
    // 'action' fica fixo em 0 (ataque basico) ate confirmarmos se existe
    // um segundo campo em algum outro opcode Elion pra golpes especiais.
    // --------------------------------------------------------------
    static void HandleAttack(void *session, const uint8_t *payload, uint32_t length)
    {
        int aIndex = GetIndexFromSession(session);
        if (aIndex < 0) return;

        ElionReader reader(payload, length);

        int16_t targetKey;
        if (!reader.ReadS16(targetKey))
            return;

        PMSG_ATTACK_RECV msg;
        msg.header.set(PROTOCOL_CODE2, sizeof(msg));
        msg.index[0] = static_cast<BYTE>(targetKey & 0xFF);
        msg.index[1] = static_cast<BYTE>((targetKey >> 8) & 0xFF);
        msg.action   = 0;                       // TODO: confirmar origem do tipo de golpe
        msg.dir      = 0;                       // TODO: usar cache do ultimo HEROANGLE da sessao

        gAttack.CGAttackRecv(&msg, aIndex);
    }

    // --------------------------------------------------------------
    // GS2CL_PROT_HEROANGLE == CL2GS_REQUEST_HEROANGLE_DATA { float Angle; }
    // O MGM classico nao tem um pacote equivalente separado - a direcao
    // normalmente vem embutida em ACTION/ATTACK/MOVE. Por isso este
    // handler so atualiza o cache local (usado por HandleAttack acima) e
    // NAO chama nenhum handler do MGM diretamente.
    // --------------------------------------------------------------
    static void HandleHeroAngle(void *session, const uint8_t *payload, uint32_t length)
    {
        ElionReader reader(payload, length);

        float angle;
        if (!reader.ReadFloat(angle))
            return;

        // TODO: converter angle (float, radianos/graus - confirmar unidade
        // no client) pra dir (BYTE 0-7, 8 direcoes) e guardar no cache da
        // sessao. A tabela de conversao angle->dir do MGM fica em Move.cpp
        // ou Attack.cpp do 345345 - vale conferir antes de implementar.
        (void)angle;
        (void)session;
    }

    // --------------------------------------------------------------
    // GS2CL_PROT_CHAT == CL2GS_REQUEST_CHAT { mu_string Message; }
    // PMSG_CHAT_RECV precisa do nome do personagem tambem (char name[10]),
    // que o Elion NAO manda nesse pacote (o servidor ja sabe quem e a
    // sessao) - o adapter tem que preencher a partir do estado do
    // personagem logado, nao do pacote.
    //
    // Ainda nao implementado aqui porque depende do ReadString (TODO em
    // ElionProtocol.h) - deixado como esqueleto pra mostrar onde entra.
    // --------------------------------------------------------------
    static void HandleChat(void * /*session*/, const uint8_t * /*payload*/, uint32_t /*length*/)
    {
        // TODO (depende de ElionReader::ReadString):
        // 1. ler Message (string prefixada)
        // 2. montar PMSG_CHAT_RECV { header; name = <nome do char da sessao>; message = Message }
        // 3. chamar CGChatRecv(&msg, aIndex)
    }

    // --------------------------------------------------------------
    // Dispatch central. Chamado pelo GameServerAdapter depois que o
    // pacote foi framed (ELION_PACKET_HEADER) e descriptografado
    // (ElionDecrypt). 'payload'/'length' sao so o corpo depois do Code.
    // --------------------------------------------------------------
    void OnClientPacket(void *session, uint16_t code, const uint8_t *payload, uint32_t length)
    {
        switch (code)
        {
        case GS2CL_PROT_MOVE:
            HandleMove(session, payload, length);
            break;

        case GS2CL_PROT_ATTACK:
            HandleAttack(session, payload, length);
            break;

        case GS2CL_PROT_HEROANGLE:
            HandleHeroAngle(session, payload, length);
            break;

        case GS2CL_PROT_CHAT:
            HandleChat(session, payload, length);
            break;

        // GS2CL_PROT_LOGIN e GS2CL_PROT_SELECTCHARACTER de proposito NAO
        // estao aqui: no MGM classico, autenticacao de conta e feita pelo
        // JoinServer (nao o GameServer), e criacao/selecao de personagem
        // fica entre GameServer + DataServer. Esses dois pacotes vao
        // precisar de um adapter proprio (ElionUserManager) que fale com
        // JoinServer/DataServer, nao so decodificar e chamar uma funcao
        // local como os exemplos acima. Fica pra o inicio real da Fase 2.

        default:
            // Opcode ainda nao mapeado - logar em modo debug pra ir
            // priorizando pela frequencia real de uso durante os testes.
            break;
        }
    }
}
