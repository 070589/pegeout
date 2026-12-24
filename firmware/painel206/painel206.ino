// Painel 206 - fase 1: le a rede VAN conforto e mostra os dados numa pagina web.
// Somente escuta: nenhum pacote e enviado para o carro.
//
// Placa: ESP32 comum (menu "ESP32 Dev Module"), CPU a 240 MHz.
// Biblioteca: "VanBus" (0xCAFEDECAF), pelo Gerenciador de Bibliotecas.
#include <VanBusRx.h>
#include <WebServer.h>
#include <WiFi.h>
#include "pagina.h"
#include "van_decode.h"

#define PINO_VAN_RX 4  // CRX/RXD do SN65HVD230. O CTX/TXD vai no 3V3, nao no ESP32.

const char* REDE_WIFI  = "Painel206";
const char* SENHA_WIFI = "peugeot206";  // troque; minimo de 8 caracteres

WebServer servidor(80);
DadosCarro carro;
bool demo = false;
unsigned long ultimoPacoteMs = 0;
uint32_t cliquesHaste = 0;  // a pagina troca de tela quando este numero aumenta
uint32_t pacotesOk = 0, pacotesErro = 0;

// Ultimo pacote de cada identificador, para descobrir o que ESTE carro transmite (/captura).
struct Captura { uint16_t iden; uint8_t n; uint8_t dados[VAN_MAX_DATA_BYTES]; uint32_t vezes; unsigned long ms; };
Captura capturas[64];
int nCapturas = 0;

void guardaCaptura(uint16_t iden, const uint8_t* d, int n)
{
    int i = 0;
    while (i < nCapturas && capturas[i].iden != iden) i++;
    if (i == nCapturas) {
        if (nCapturas == 64) return;
        nCapturas++;
        capturas[i].iden = iden;
        capturas[i].vezes = 0;
    }
    capturas[i].n = n;
    memcpy(capturas[i].dados, d, n);
    capturas[i].vezes++;
    capturas[i].ms = millis();
}

void leVan()
{
    TVanPacketRxDesc pkt;
    while (VanBusRx.Receive(pkt)) {
        if (!pkt.CheckCrc()) { pacotesErro++; continue; }
        pacotesOk++;
        ultimoPacoteMs = millis();
        const int n = pkt.DataLen();
        if (n < 0 || n > VAN_MAX_DATA_BYTES) continue;
        guardaCaptura(pkt.Iden(), pkt.Data(), n);
        if (demo) continue;
        const bool antes = carro.botaoHaste;
        vanDecodifica(pkt.Iden(), pkt.Data(), n, carro);
        if (carro.botaoHaste && !antes) cliquesHaste++;
    }
}

// Valores ficticios para testar a pagina na bancada, sem o carro.
void simula()
{
    const float s = millis() / 1000.0f;
    carro = DadosCarro();
    carro.velocidade = 50 + 45 * sinf(s / 6);
    carro.rpm = 1900 + 1100 * sinf(s / 2);
    carro.tempAgua = 80;
    carro.tempExterna = 29;
    carro.hodometro = 125451;
    carro.combustivel = 24;
    carro.motorLigado = true;
    carro.farolLigado = (int)(s / 20) % 2;
    carro.consumoInst = 9.5f + 3 * sinf(s / 3);
    carro.trip[0].media = 10.8f; carro.trip[0].distancia = 935; carro.trip[0].velMedia = 19;
    carro.trip[1].media = 9.1f;  carro.trip[1].distancia = 42;  carro.trip[1].velMedia = 38;
    carro.autonomia = 113;
    if ((int)(s / 8) % 2) carro.alertas[5] = 0x01;  // freio de mao
}

void campo(String& j, const char* nome, float v, int casas = 0)
{
    j += '"'; j += nome; j += "\":";
    if (isnan(v)) j += "null"; else j += String(v, casas);
    j += ',';
}
void campoInt(String& j, const char* nome, long v)
{
    j += '"'; j += nome; j += "\":";
    if (v < 0) j += "null"; else j += v;
    j += ',';
}

void enviaDados()
{
    String j;
    j.reserve(900);
    j = "{";
    campo(j, "vel", carro.velocidade);
    campo(j, "rpm", carro.rpm);
    campo(j, "agua", carro.tempAgua);
    campo(j, "ext", carro.tempExterna, 1);
    campo(j, "km", carro.hodometro);
    campoInt(j, "comb", carro.combustivel);
    campo(j, "inst", kmPorLitro(carro.consumoInst), 1);
    campoInt(j, "aut", carro.autonomia);
    for (int i = 0; i < 2; i++) {
        const String p = i ? "t2" : "t1";
        campo(j, (p + "media").c_str(), kmPorLitro(carro.trip[i].media), 1);
        campoInt(j, (p + "dist").c_str(), carro.trip[i].distancia);
        campoInt(j, (p + "vel").c_str(), carro.trip[i].velMedia);
    }
    campoInt(j, "portas", carro.portas);
    campoInt(j, "cliques", cliquesHaste);
    j += "\"noite\":"; j += carro.farolLigado ? "true" : "false";
    j += ",\"demo\":"; j += demo ? "true" : "false";
    j += ",\"van\":"; j += (ultimoPacoteMs && millis() - ultimoPacoteMs < 3000) ? "true" : "false";
    j += ",\"alertas\":[";
    bool primeiro = true;
    for (int i = 0; i < VAN_N_BYTES_ALERTA * 8; i++) {
        const char* t = vanAlertaAtivo(carro, i) ? vanTextoAlerta(i) : nullptr;
        if (!t) continue;
        if (!primeiro) j += ',';
        primeiro = false;
        j += '"'; j += t; j += '"';
    }
    j += "]}";
    servidor.send(200, "application/json", j);
}

void enviaCaptura()
{
    String s = "Pacotes OK: " + String(pacotesOk) + "  com erro: " + String(pacotesErro) + "\n\nIDEN  vezes  ha(ms)  dados\n";
    char b[48];
    for (int i = 0; i < nCapturas; i++) {
        const Captura& c = capturas[i];
        snprintf(b, sizeof b, "%03X  %6lu  %6lu  ", c.iden, (unsigned long)c.vezes, millis() - c.ms);
        s += b;
        for (int k = 0; k < c.n; k++) { snprintf(b, sizeof b, "%02X ", c.dados[k]); s += b; }
        s += '\n';
    }
    servidor.send(200, "text/plain; charset=utf-8", s);
}

void setup()
{
    Serial.begin(115200);
    WiFi.mode(WIFI_AP);
    WiFi.softAP(REDE_WIFI, SENHA_WIFI);
    servidor.on("/", [] { servidor.send_P(200, "text/html; charset=utf-8", PAGINA); });
    servidor.on("/dados", enviaDados);
    servidor.on("/captura", enviaCaptura);
    servidor.on("/demo", HTTP_POST, [] {
        demo = !demo;
        carro = DadosCarro();
        servidor.send(200, "text/plain", demo ? "1" : "0");
    });
    servidor.begin();
    // A interrupcao fica no nucleo 1 (o do Arduino); o Wi-Fi roda no nucleo 0.
    VanBusRx.Setup(PINO_VAN_RX, 60);
    Serial.printf("Wi-Fi \"%s\" - abra http://%s\n", REDE_WIFI, WiFi.softAPIP().toString().c_str());
}

void loop()
{
    leVan();
    if (demo) simula();
    servidor.handleClient();
}
