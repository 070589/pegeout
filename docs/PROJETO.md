# Projeto Painel 206

## Carro deste projeto

- Peugeot 206 1.6 Feline 2006. Câmbio: a confirmar.
- Rádio não original: localizar os fios da VAN no chicote antes de ligar.
- iPhone para uso diário e tablet Android disponível.
- Visor central atual: cerca de 180 × 58 × 75 mm por fora (medida de anúncio, a confirmar). Janela visível: pendente.

## 1. O que os vídeos mostram

| Item | O que aparece | Certeza |
|---|---|---|
| Carro | 206 Feline 1.6 16V Flex (linha "Veículo" do app; ano e pneu ilegíveis) | Legível, com pouca nitidez |
| Processador | ESP32 (o app diz "Conectado à ESP32 pelo Wi-Fi") | Visto no vídeo |
| Visor | LCD colorido em barra (a capa do álbum aparece colorida), atrás da moldura original | Visto; modelo e tamanho não são citados |
| Dados do carro | Rede VAN conforto | Muito provável: os alertas são os mesmos da VAN, inclusive "falha no acendimento automático" |
| Música, capa e hora | Enviadas por um app Android próprio, "206 LCD", via Wi-Fi | Visto no vídeo |
| Troca de tela | Um botão: 1 clique próximo, 2 abrir, 3 voltar | Visto; qual botão não aparece. Provavelmente o da ponta da haste do limpador, que passa pela VAN |

Telas: Mídia → Painel → Consumo → Trip → Alertas → Ajustes, em ciclo.

- **Painel:** velocidade, RPM, marcha, água, combustível, hodômetro e aviso de troca (2000 rpm).
- **Consumo:** instantâneo, média, velocidade média.
- **Trip:** distância, velocidade média, consumo, autonomia.
- **Alertas:** aviso em tela cheia e depois lista (freio de mão, porta, falhas).
- **Ajustes:** Tela, Consumo, Wi-Fi, Extra (0–100, 200 m), Veículo (cálculo da marcha), Temas.
- Tema noturno automático ao ligar a lanterna. Pelo app: cor, brilho e contraste.

## 2. De onde vem cada dado

| Pacote VAN | Conteúdo |
|---|---|
| `824` | RPM, velocidade |
| `8A4` | água, temperatura externa, hodômetro, lanterna, dimmer |
| `4FC` | nível de combustível |
| `564` | portas, consumo, médias, autonomia, botão da haste |
| `524` | alertas |

A **marcha** não vem pronta no câmbio manual: é calculada por RPM ÷ velocidade.
O formato é conhecido, mas cada versão do 206 pode transmitir só parte disso. A fase 1 serve para descobrir.

## 3. Peças da fase 1

- ESP32 comum de 30 ou 38 pinos (ESP32-WROOM-32, "DevKit V1"). Não use S2, S3 nem C3 nesta fase.
- Módulo **SN65HVD230** (transceptor CAN de 3,3 V).
- Conversor 12 V → 5 V automotivo, fusível de 1 A e fios. Para o primeiro teste basta um power bank.

**Não compre o LCD ainda.** Antes, meça a abertura (seção 6).

## 4. Ligação

O conector ISO A (preto, atrás do rádio) costuma ter a VAN. Se a central não for a original,
os dois fios podem estar soltos ou isolados no chicote.

| ISO A | SN65HVD230 | ESP32 |
|---|---|---|
| pino 2 (DATA) | CANL | – |
| pino 3 (/DATA) | CANH | – |
| pino 8 (massa) | GND | GND |
| – | 3V3 | 3V3 |
| – | CRX | GPIO 4 |
| – | CTX | **3V3** (assim o módulo só escuta) |

CANH/CANL parecem invertidos, mas é assim que funciona na VAN.

**Cuidados**
- Retire o resistor de **120 Ω** do módulo SN65HVD230. Ele pode atrapalhar os outros equipamentos do carro.
- Confira os pinos no **seu** carro com multímetro: nenhum dos dois fios de dados pode ter 12 V. Se tiver, não ligue.
- Faça as ligações com a ignição desligada e emende em paralelo, sem cortar os fios originais.
- Na instalação definitiva, use o 12 V que desliga com o carro, com fusível. O 12 V permanente descarrega a bateria.
- Não alimente pelo USB e pelo conversor ao mesmo tempo.
- O 206 usa esta rede a partir das versões multiplexadas (fim de 2001 em diante). O 2006 deve ter; a fase 1 confirma.

## 5. Teste no carro

1. Na Arduino IDE, instale o pacote de placas **esp32** (Espressif) e a biblioteca **VanBus**.
   Conferido com esp32 2.0.17 e VanBus 0.5.1.
2. Abra `firmware/painel206/painel206.ino`, escolha **ESP32 Dev Module**, 240 MHz, e grave.
3. No celular, entre no Wi-Fi `Painel206` (senha `peugeot206`) e abra `http://192.168.4.1`.
4. Na bancada, toque em **Demonstração** para ver as telas funcionando.
5. No carro, com o motor ligado e parado, desligue a demonstração e abra **Captura VAN**.
   Anote ou fotografe a lista em cada situação: motor ligado, freio de mão, cada porta, lanterna, botão da haste.

| Resultado | O que fazer |
|---|---|
| "Pacotes OK" subindo | A VAN funciona: compare os valores com o painel do carro |
| Só "com erro" | Inverta CANH e CANL; confira a massa e encurte os fios |
| Tudo zero | Confira pinos, CRX no GPIO 4 e ignição ligada |

## 6. Medidas para escolher o LCD

Com a moldura do visor central solta, anote:

- largura e altura da janela visível (mm);
- largura, altura e profundidade internas do alojamento (mm);
- foto do conector traseiro do visor original.

O LCD precisa ser em barra, IPS e com brilho alto, para ser lido no sol.
Guarde o visor original: se algo no carro depender dele, dá para voltar atrás.

### Displays avaliados

Medidas de anúncios e fichas de painéis equivalentes; conferir o desenho do vendedor antes de comprar.

| Display | Módulo (mm) | Área ativa (mm) | Interface | Situação |
|---|---|---|---|---|
| 7,84" 1280×400 | ~205 × 67 × 4,6 | 190 × 59 | MIPI DSI | Não cabe na carcaça de 180 × 58; exige ESP32-P4 |
| **6,2" 960×360 (ER-TFT062-1)** | 156 × 59,9 × 2,3 | 147,5 × 55,3 | RGB + SPI | **Escolhido**, sem touch; ESP32 comum + placa LT7680 |
| 4,58" 960×320 (ER-TFT4.58-1) | 118 × 40 × 2 | 110 × 37 | RGB + SPI | Cabe com folga, mas é pequeno; ESP32-S3 |

### Display escolhido: ER-TFT062-1 com placa controladora LT7680

- Comprar no mesmo pedido: display **sem touch** + **LT7680 Controller Board with FFC and ZIF Connector** (ER-PCBA5981-1).
  Com touch o vidro sobe para 162,5 × 67,9 mm. A opção com *Arduino Shield* não serve para o ESP32.
- A placa (32 × 48,2 mm) guarda a imagem, gera o sinal RGB e alimenta a luz de fundo (9 V, 75 a 100 mA).
  O fabricante testou o conjunto com o ESP32-WROOM-32, a mesma placa da fase 1.
- O display encaixa direto no CON2 da placa; o conector ZIF avulso de 40 pinos é dispensável.
- O CON1 é para cabo flat de 20 vias, passo de 1,0 mm (medido no desenho). Para chegar ao ESP32, usar um
  **adaptador FFC/FPC de 20 vias, 1,0 mm, para DIP 2,54 mm**. O cabo pode inverter a numeração:
  conferir GND e VDD com o multímetro antes de energizar.
- Brilho de 550 cd/m²; a ficha informa que **não** é próprio para sol direto.
- Ficha, exemplo para ESP32 e modelo 3D (STEP) na
  [página do produto](https://www.buydisplay.com/bar-type-6-2-inch-360x960-ips-tft-lcd-display-spi-rgb-interface).

| Placa LT7680 (CON1) | ESP32 |
|---|---|
| 1, 2 GND | GND |
| 3, 4 VDD | 5V |
| 5 CS | GPIO 5 |
| 6 SDO | GPIO 19 |
| 7 SDI | GPIO 23 |
| 8 SCLK | GPIO 18 |
| 9 BL | 3V3 (ou um GPIO com PWM, para o dimmer) |
| 11 RESET | GPIO 16 |
| 16 LCD_CS | GPIO 14 |
| 18 LCD_DIN | GPIO 12 |
| 19 LCD_SCLK | GPIO 13 |

O GPIO 4 continua livre para a VAN. O GPIO 12 define a tensão da memória ao ligar: se a placa não iniciar,
trocar esse sinal de pino no programa.

### Moldura em 3D

O módulo (59,9 mm) é mais alto que a carcaça original (58 mm), então a peça substitui a carcaça inteira.
Prever 0,5 mm de folga em volta do display, espaço atrás para as duas placas e o cabo, e aba contra o sol.
Usar PETG, ABS ou ASA; PLA deforma com o calor do painel.

## 7. Fases

1. **Ler a VAN** e mostrar no celular. *Código pronto; falta testar no carro.*
2. **Desenhar as telas no LCD** pela placa LT7680. Confirmar se a leitura da VAN convive com o visor
   no mesmo ESP32; se houver erros de leitura, usar um ESP32 para cada função.
3. **Ajustes, marcha, 0–100 e temas**, com o botão da haste.
4. **Música, hora e cor.** Dois caminhos:
   - *iPhone, sem app:* o ESP32 lê música, artista e álbum por Bluetooth LE (Apple Media Service) e a hora
     (Current Time Service). Não traz a capa. Cor e brilho ficam na página web.
   - *Tablet Android, com app próprio, como no vídeo:* inclui a capa, mas só da música que toca no tablet.
5. **Instalação definitiva:** fonte protegida, suporte impresso em 3D e acabamento.

## 8. Referências

- <https://github.com/0xCAFEDECAF/VanBus>: biblioteca usada
- <https://github.com/morcibacsi/PSAVanCanBridge>: formato dos pacotes e carros compatíveis
- <https://github.com/morcibacsi/esp32_rmt_van_rx>: esquema de ligação
