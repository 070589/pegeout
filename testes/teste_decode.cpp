// g++ -std=c++11 -Wall -Wextra -o /tmp/teste testes/teste_decode.cpp && /tmp/teste
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include "../firmware/painel206/van_decode.h"

static bool perto(float a, float b) { return fabsf(a - b) < 0.051f; }

int main()
{
    DadosCarro c;
    assert(isnan(c.rpm) && c.combustivel == -1);

    // Valores vistos no video: 778 rpm parado, 80 graus, 125.451 km, 29 graus, 24 %.
    const uint8_t painel[] = {0x18, 0x50, 0x00, 0x00, 0, 0, 0};
    assert(vanDecodifica(VAN_PAINEL, painel, 7, c));
    assert(perto(c.rpm, 778) && perto(c.velocidade, 0));
    const uint8_t semDado[] = {0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0};
    assert(vanDecodifica(VAN_PAINEL, semDado, 7, c) && isnan(c.rpm) && isnan(c.velocidade));

    const uint8_t motor[] = {0x8F, 0x07, 119, 0x13, 0x24, 0x6E, 138};  // 0x13246E = 1254510
    assert(vanDecodifica(VAN_MOTOR, motor, 7, c));
    assert(perto(c.tempAgua, 80) && perto(c.tempExterna, 29) && perto(c.hodometro, 125451));
    assert(c.motorLigado && !c.farolLigado && !c.re && c.dimmer == 15);

    uint8_t luzes[14] = {0};
    luzes[7] = 24;
    assert(vanDecodifica(VAN_LUZES, luzes, 11, c) && c.combustivel == 24);
    luzes[7] = 0xFF;
    assert(vanDecodifica(VAN_LUZES, luzes, 14, c) && c.combustivel == -1);

    uint8_t comp[27] = {0};
    comp[7] = 0x40; comp[10] = 1; comp[11] = 19; comp[12] = 0xFF;
    comp[14] = 935 >> 8; comp[15] = 935 & 0xFF; comp[17] = 108;
    comp[22] = comp[23] = 0xFF; comp[25] = 113;
    assert(vanDecodifica(VAN_COMPUTADOR, comp, 27, c));
    assert(c.portas == 0x40 && c.botaoHaste && c.autonomia == 113 && isnan(c.consumoInst));
    assert(c.trip[0].distancia == 935 && c.trip[0].velMedia == 19 && c.trip[1].velMedia == -1);
    assert(perto(kmPorLitro(c.trip[0].media), 9.26f));
    assert(isnan(kmPorLitro(0)) && isnan(kmPorLitro(NAN)));

    uint8_t alertas[16] = {0};
    alertas[5] = 0x01; alertas[3] = 0x20;
    assert(vanDecodifica(VAN_ALERTAS, alertas, 16, c));
    assert(vanAlertaAtivo(c, 0x28) && vanAlertaAtivo(c, 0x1D) && !vanAlertaAtivo(c, 0x29));

    // Tamanho errado ou pacote desconhecido nao altera nada.
    assert(!vanDecodifica(VAN_PAINEL, painel, 6, c) && isnan(c.rpm));
    assert(!vanDecodifica(0x123, painel, 7, c));
    puts("OK");
}
