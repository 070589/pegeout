# Painel digital para Peugeot 206

Computador de bordo digital no lugar do visor central original, lendo a rede VAN do carro
(inspirado no projeto do @planob.garage).

**Estado:** fase 1. Compila e passa nos testes no PC; ainda não foi testado no carro.

- [docs/PROJETO.md](docs/PROJETO.md): análise dos vídeos, peças, ligação, passo a passo e fases
- `firmware/painel206/`: programa do ESP32
- `testes/`: teste da decodificação, roda no PC

```
g++ -std=c++11 -Wall -Wextra -o /tmp/teste testes/teste_decode.cpp && /tmp/teste
```
