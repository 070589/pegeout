// Decodificacao dos pacotes da rede VAN conforto (PSA / AEE2001) usados pelo painel.
// Nao depende do Arduino: e testado no PC em testes/teste_decode.cpp.
//
// Formatos conferidos com os projetos abertos:
//   https://github.com/0xCAFEDECAF/VanBus           (examples/PacketParser)
//   https://github.com/morcibacsi/PSAVanCanBridge   (Protocol/AEE2001/Structs)
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>

constexpr uint16_t VAN_PAINEL   = 0x824;  // rpm e velocidade
constexpr uint16_t VAN_MOTOR    = 0x8A4;  // temperaturas, hodometro, chave, dimmer
constexpr uint16_t VAN_LUZES    = 0x4FC;  // luzes, nivel de combustivel
constexpr uint16_t VAN_COMPUTADOR = 0x564;  // portas, medias, autonomia, botao da haste
constexpr uint16_t VAN_ALERTAS  = 0x524;  // mensagens do computador de bordo

constexpr int VAN_N_BYTES_ALERTA = 9;  // bytes 0..8 sao bits de alerta; o 9 e o indice da mensagem

// NAN (ou -1 nos inteiros) = o carro ainda nao informou o valor.
struct DadosCarro {
    float rpm = NAN;
    float velocidade = NAN;      // km/h
    float tempAgua = NAN;        // graus C
    float tempExterna = NAN;     // graus C
    float hodometro = NAN;       // km
    int   combustivel = -1;      // %
    int   dimmer = -1;           // 0..15
    bool  farolLigado = false;   // lanterna ligada: usar o tema noturno
    bool  motorLigado = false;
    bool  re = false;
    float consumoInst = NAN;     // L/100 km
    struct Trip { float media = NAN; int distancia = -1; int velMedia = -1; } trip[2];
    int   autonomia = -1;        // km
    uint8_t portas = 0;          // bits: 7 DD, 6 DE, 5 TD, 4 TE, 3 porta-malas
    bool  botaoHaste = false;
    uint8_t alertas[VAN_N_BYTES_ALERTA] = {0};
};

inline uint16_t vanU16(const uint8_t* p) { return (uint16_t)(p[0] << 8 | p[1]); }

// O carro informa L/100 km; no Brasil usamos km/L.
inline float kmPorLitro(float l100) { return (isnan(l100) || l100 <= 0) ? NAN : 100.0f / l100; }

// Atualiza "c" com um pacote ja validado por CRC.
// Retorna false se o pacote nao interessa ou tem tamanho inesperado.
inline bool vanDecodifica(uint16_t iden, const uint8_t* d, int n, DadosCarro& c)
{
    switch (iden) {
    case VAN_PAINEL: {
        if (n != 7) return false;
        const uint16_t r = vanU16(d), v = vanU16(d + 2);
        c.rpm = r == 0xFFFF ? NAN : r / 8.0f;
        c.velocidade = v == 0xFFFF ? NAN : v / 100.0f;
        return true;
    }
    case VAN_MOTOR:
        if (n != 7) return false;
        c.farolLigado = !(d[0] & 0x80);
        c.dimmer = d[0] & 0x0F;
        c.motorLigado = d[1] & 0x04;
        c.re = d[1] & 0x20;
        c.tempAgua = d[2] == 0xFF ? NAN : d[2] - 39.0f;
        c.hodometro = ((uint32_t)d[3] << 16 | (uint32_t)d[4] << 8 | d[5]) / 10.0f;
        c.tempExterna = d[6] == 0xFF ? NAN : d[6] / 2.0f - 40.0f;
        return true;
    case VAN_LUZES:
        if (n != 11 && n != 14) return false;
        c.combustivel = d[7] == 0xFF ? -1 : d[7];
        return true;
    case VAN_COMPUTADOR: {
        if (n != 27) return false;
        c.portas = d[7] & 0xF8;
        c.botaoHaste = d[10] & 0x01;
        for (int i = 0; i < 2; i++) {
            const uint16_t dist = vanU16(d + 14 + 4 * i), cons = vanU16(d + 16 + 4 * i);
            c.trip[i].velMedia = d[11 + i] == 0xFF ? -1 : d[11 + i];
            c.trip[i].distancia = dist == 0xFFFF ? -1 : dist;
            c.trip[i].media = cons == 0xFFFF ? NAN : cons / 10.0f;
        }
        const uint16_t inst = vanU16(d + 22), aut = vanU16(d + 24);
        c.consumoInst = inst == 0xFFFF ? NAN : inst / 10.0f;
        c.autonomia = aut == 0xFFFF ? -1 : aut;
        return true;
    }
    case VAN_ALERTAS:
        if (n != 14 && n != 16) return false;
        memcpy(c.alertas, d, VAN_N_BYTES_ALERTA);
        return true;
    }
    return false;
}

// Texto de cada bit de alerta (indice = byte * 8 + bit). nullptr = nao mostrar: ou o bit e
// so informativo (portas travadas, limpador automatico...) ou nao se sabe o que significa.
inline const char* vanTextoAlerta(int i)
{
    switch (i) {
    case 0x00: return "PRESSÃO DOS PNEUS BAIXA";
    case 0x03: return "FLUIDO DE FREIO BAIXO";
    case 0x06: return "TEMPERATURA DO ÓLEO ALTA";
    case 0x07: return "MOTOR SUPERAQUECIDO";
    case 0x0B: return "TAMPA DO TANQUE ABERTA";
    case 0x0D: return "NÍVEL DA ÁGUA BAIXO";
    case 0x0E: return "PRESSÃO DO ÓLEO INSUFICIENTE";
    case 0x0F: return "NÍVEL DO ÓLEO BAIXO";
    case 0x10: return "FALHA ANTIPOLUIÇÃO (INJEÇÃO)";
    case 0x11: return "PASTILHAS DE FREIO GASTAS";
    case 0x13: return "FALHA NO CÂMBIO AUTOMÁTICO";
    case 0x14: return "FALHA NO ESP/ASR";
    case 0x15: return "FALHA NO ABS";
    case 0x17: return "FALHA NO SISTEMA DE FREIO";
    case 0x18: return "FALHA NO AIRBAG LATERAL";
    case 0x19: return "FALHA NO AIRBAG";
    case 0x1B: return "TEMPERATURA DO MOTOR ALTA";
    case 0x1D: return "FALHA NO ACENDIMENTO AUTOMÁTICO";
    case 0x1E: return "FALHA NO LIMPADOR AUTOMÁTICO";
    case 0x24: return "BATERIA FRACA";
    case 0x25: return "FALHA NA CARGA DA BATERIA";
    case 0x27: return "FALHA NO CATALISADOR";
    case 0x28: return "FREIO DE MÃO ACIONADO";
    case 0x29: return "CINTO DE SEGURANÇA SOLTO";
    case 0x2B: return "ÁGUA DO LIMPADOR BAIXA";
    case 0x2C: return "VELOCIDADE ALTA";
    case 0x2D: return "CHAVE NA IGNIÇÃO";
    case 0x2E: return "LANTERNA LIGADA";
    case 0x33: return "PILHA DO CONTROLE FRACA";
    case 0x37: return "COMBUSTÍVEL BAIXO";
    case 0x46: return "FALHA NO IMOBILIZADOR";
    }
    return nullptr;
}

inline bool vanAlertaAtivo(const DadosCarro& c, int i) { return c.alertas[i / 8] >> (i % 8) & 1; }
