# 📟 Ensaio 03: ESC Unidirecional com Telemetria e Exibição em Display LCD 16x2 I2C

Documentação técnica do firmware para acionamento de motores brushless (BLDC 1806), aquisição inercial de alta velocidade com acelerômetro ADXL345 e **exibição local em tempo real em display de cristal líquido (LCD 16x2 I2C)**, desenvolvido para a bancada de ensaios vibratórios da equipe **Ad Astra (IFSC / OBSAT)**.

---

## 📌 Visão Geral e Objetivo

Nos ensaios anteriores (01 e 02), a visualização da frequência de excitação e da aceleração dependia obrigatoriamente de um computador conectado via cabo USB com o Monitor Serial aberto a 115200 baud. 

Este ensaio adiciona um **Display LCD 16x2 com interface I2C (PCF8574)** compartilhando o mesmo barramento de dados com o acelerômetro digital. O objetivo é transformar a bancada em um sistema de ensaio **stand-alone**, permitindo que o operador:
1. Visualize instantaneamente a **largura de pulso PWM (µs)** e o **percentual de acelerador (%)** aplicados ao motor.
2. Acompanhe a **frequência mecânica medida ($f$ em Hz)** e a **amplitude de aceleração de pico ($A$ em $g$)** diretamente na bancada.
3. Mantenha o controle manual interativo e a **parada de emergência imediata** via Monitor Serial.

---

## 🔌 1. Esquema Elétrico e Conexões na Bancada

O módulo expansor I2C do display LCD é conectado em **paralelo** no mesmo barramento I2C (`SDA = GPIO 21` e `SCL = GPIO 22`) da ESP32 e do módulo ADXL345. 

> [!IMPORTANT]
> **Alimentação de 5 V no Display:** O pino `VCC` do display LCD deve ser conectado ao pino **`VIN` (5 V da porta USB)** da ESP32. A alimentação em 3,3 V não fornece tensão suficiente para a polarização dos cristais líquidos (HD44780) nem para o backlight, resultando em tela apagada ou caracteres sem contraste legível.

```text
 [ ESP32-WROOM-32 ]                         [ Módulo GY-291 (ADXL345) ]
     3V3 (3.3V)   ──────────────────────────►  VCC
     GND          ──────────┬───────────────►  GND
     GPIO 21 (SDA)──────────┼──┬────────────►  SDA
     GPIO 22 (SCL)──────────┼──┼─┬──────────►  SCL
     3V3          ──────────┼──┼─┼──────────►  CS   (Mantém em modo I2C)
     GND          ──────────┴──┼─┼──────────►  SDO  (Garante endereço 0x53)
                               │ │
 [ Display LCD 16x2 I2C ]      │ │
     VIN (5V USB) ─────────┐   │ │
     GND          ─────────┼───┘ │
     SDA          ─────────┼─────┘
     SCL          ─────────┼───────┘
                           │
 [ ESC Unidirecional ]     │
     GPIO 13      ─────────┼────────────────►  Fio FINO Branco/Amarelo (Sinal PWM)
     GND          ─────────┘                   Fio FINO Preto/Marrom (GND comum de sinal)
    (Isolado)                                  Fio FINO Vermelho (BEC 5V cortado/isolado)
     Fonte 12V    ──────────────────────────►  Fios GROSSOS da ESC (Vermelho no +, Preto no -)
```

---

## 📋 2. Tabela de Pinagem Resumida

| Dispositivo / Componente | Pino do Módulo | Conexão no Circuito / ESP32 | Tensão / Nível Lógico | Observações Técnicas |
| :--- | :--- | :--- | :---: | :--- |
| **Display LCD 16x2 I2C** | `VCC` | `VIN` da ESP32 | 5,0 V (USB) | Tensão obrigatória para nitidez dos caracteres e luz de fundo (*backlight*). |
| | `GND` | `GND` da ESP32 | 0 V (Terra) | Referência elétrica comum. |
| | `SDA` | `GPIO 21` da ESP32 | 3,3 V / 5 V tol. | Linha serial de dados I2C (compartilhada no barramento). |
| | `SCL` | `GPIO 22` da ESP32 | 3,3 V / 5 V tol. | Linha serial de clock I2C (compartilhada no barramento). |
| **ADXL345 (GY-291)** | `VCC` | `3V3` da ESP32 | 3,3 V | **Não ligar em 5 V** para evitar queima do sensor MEMS. |
| | `GND` | `GND` da ESP32 | 0 V (Terra) | Referência elétrica comum. |
| | `CS` | `3V3` da ESP32 | 3,3 V (Nível Alto) | Desativa o barramento SPI e força o sensor a operar em I2C. |
| | `SDO` | `GND` da ESP32 | 0 V (Nível Baixo) | Seleciona o endereço I2C físico padrão como **`0x53`**. |
| | `SDA` | `GPIO 21` da ESP32 | 3,3 V | Linha de dados I2C em paralelo com o display. |
| | `SCL` | `GPIO 22` da ESP32 | 3,3 V | Linha de clock I2C em paralelo com o display. |
| **Chicote do ESC (Sinal)** | Sinal (Branco/Amarelo) | `GPIO 13` da ESP32 | 3,3 V (PWM) | Trem de pulsos de 50 Hz (1000 µs a 2000 µs). |
| | GND (Preto/Marrom) | `GND` da ESP32 | 0 V (Terra) | **Obrigatório:** Terra comum para fechar a malha do sinal PWM. |
| | 5V BEC (Vermelho) | **NÃO CONECTAR** | Isolado | Isolar com espaguete termorretrátil ou fita isolante para evitar conflito com a USB. |
| **Potência da ESC** | Cabos grossos | Fonte DC 12 V / Bateria 3S | 11,1 V – 12,6 V | Alimentação de alta corrente para o motor BLDC 1806. |

---

## 🧠 3. Topologia e Otimização do Barramento I2C

O barramento I2C da ESP32 é configurado em **Fast Mode (400 kHz)** via `Wire.setClock(400000)`. Convivem dois nós escravos com endereços distintos:

```text
                         [ MESTRE: ESP32 ]
                     SDA (GPIO 21) │ SCL (GPIO 22)
                 (Barramento I2C @ 400 kHz Fast Mode)
                                   ├───┐
                                   │   │
                   ┌───────────────┘   └───────────────┐
                   ▼                                   ▼
        [ SLAVE 1: ADXL345 ]                [ SLAVE 2: LCD 16x2 ]
          Endereço: 0x53                      Endereço: 0x27 (ou 0x3F)
      Aquisição Contínua (1 kHz)          Atualização Condicional (500 ms)
```

### ⚡ Estratégia de Não Bloqueio (Taxa de Amostragem vs. Atualização de Tela)
* **Desafio da Concorrência:** Para medir vibrações senoidais de até **233 Hz** respeitando o Teorema de Nyquist ($f_s \ge 2 \cdot f_{sinal}$), o acelerômetro deve ser amostrado a cada **1 ms (1000 Hz)**. Uma escrita completa no LCD 16x2 via expansor PCF8574 consome cerca de 2 a 3 ms de barramento. Se a tela fosse atualizada a cada ciclo de medição, a taxa de amostragem cairia drasticamente, corrompendo a leitura inercial.
* **Solução Implementada no Firmware:**
  1. A aquisição do ADXL345 ocorre pontualmente a cada **1000 µs** (`micros() - ultimoTempoAmostra >= 1000`).
  2. A tela é atualizada em uma janela periódica de **500 ms** (`millis() - ultimoPrint >= 500`).
  3. **Histerese de Atualização:** A função `atualizarLinhaMedicoes()` só envia pacotes de dados para o LCD caso a frequência varie em $\ge 0{,}5\text{ Hz}$ ou a aceleração varie em $\ge 0{,}05\text{ g}$. Dessa forma, o tráfego do barramento permanece predominantemente livre para o sensor.

---

## 🖥️ 4. Layout e Formatação do Display LCD 16x2

O display organiza as informações em duas linhas com exatamente 16 caracteres de largura fixa, formatadas via `snprintf()`:

```text
┌────────────────┐
│PWM:1500us (50%)│  <-- Linha 0: Largura de pulso e percentual do motor
│F: 233.1Hz 4.52g│  <-- Linha 1: Frequência medida (Hz) e amplitude de pico (g)
└────────────────┘
 0123456789012345 (Colunas 0 a 15)
```

* **Linha 0 — Status do Acionamento:** Atualizada imediatamente assim que o operador altera a velocidade via Serial.
* **Linha 1 — Telemetria de Vibração:**
  * `F: 233.1Hz`: Frequência instantânea do eixo vertical estimada por contagem de cruzamento por zero com histerese de $\pm 0{,}15\text{ g}$.
  * `4.52g`: Amplitude de aceleração senoidal de pico ($A_{pico} = (Z_{\max} - Z_{\min}) / 2$), descontado o campo gravitacional de 1 g por meio de filtro passa-baixas.

---

## 🎮 5. Comandos Interativos no Monitor Serial (115200 baud)

O sistema aceita comandos em tempo real pelo Monitor Serial da Arduino IDE:

| Comando | Ação | Efeito no Circuito |
| :---: | :--- | :--- |
| **`0` a `100`** | Define percentual de aceleração | Mapeia linearmente de 1000 µs (0%) a 2000 µs (100%). Exemplo: `50` $\rightarrow$ 1500 µs. |
| **`1000` a `2000`** | Define pulso direto em microssegundos | Permite ajuste fino de pulso. Exemplo: `1650` $\rightarrow$ 1650 µs (~65%). |
| **`+`** ou **`=`** | Incrementa +2,5% de acelerador | Aumenta o pulso em +25 µs. |
| **`-`** ou **`_`** | Decrementa -2,5% de acelerador | Diminui o pulso em -25 µs. |
| **`s`**, **`S`** ou **`ESPAÇO`** | **PARADA DE EMERGÊNCIA** | Desliga imediatamente o motor (envia 1000 µs). |

---

## 📦 6. Bibliotecas Necessárias

Instale as seguintes bibliotecas através do **Gerenciador de Bibliotecas da Arduino IDE** (`Ctrl + Shift + I`):

1. **`ESP32Servo`** (por *Kevin Harrington*):
   - Responsável pela alocação precisa de timers de hardware para o sinal PWM de 50 Hz no ESP32.
2. **`LiquidCrystal_I2C`** (por *Frank de Brabander* ou *Marco Schwartz*):
   - Gerencia a comunicação I2C de 4 bits com o chip expansor PCF8574T do display LCD.
3. **`Wire.h`** (Nativa do ESP32 Core):
   - Comunicação I2C de baixo nível para registradores do ADXL345.

---

## 🛠️ 7. Guia Prático de Bancada & Diagnóstico (Troubleshooting)

### 7.1 Ajuste do Contraste (Trimpot Traseiro)
* Ao ligar pela primeira vez, é muito comum que o display acenda o *backlight*, mas nenhum caractere fique visível (tela totalmente em branco ou retângulos pretos preenchidos).
* **Solução:** Com o circuito energizado, gire lentamente o potenciômetro trimpot azul localizado na plaquinha I2C atrás do display usando uma pequena chave Phillips ou de fenda, até que o texto fique nítido e com contraste ideal.

### 7.2 Diagnóstico do Endereço I2C (`0x27` vs. `0x3F`)
* O firmware vem pré-configurado com o endereço `#define LCD_ADDR 0x27` (típico para expansores PCF8574).
* Se o LCD acender o backlight, o contraste estiver ajustado, mas o texto não inicializar:
  * O seu display provavelmente possui o chip PCF8574A (sufixo 'A'), cujo endereço padrão é **`0x3F`**.
  * Altere a linha 14 do código para:
    ```cpp
    #define LCD_ADDR 0x3F
    ```
  * Grave novamente o código na ESP32.

### 7.3 Isolamento Elétrico e Alimentação
* Nunca ligue o fio vermelho de 5 V do chicote de sinal da ESC se a ESP32 estiver ligada ao computador pela USB. Isso evita retorno de corrente ou queima da porta USB da bancada.
* Certifique-se de que o GND da ESP32 e o GND da ESC estejam interligados para garantir a mesma referência de 0 V para o sinal PWM.
