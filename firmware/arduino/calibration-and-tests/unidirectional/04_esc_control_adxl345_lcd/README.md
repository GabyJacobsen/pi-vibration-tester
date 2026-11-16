# 🎯 Ensaio 04: Sistema Autônomo de Ensaio Vibratório com IHM e Controle em Malha Fechada
## (ESP32 + ESC Unidirecional + ADXL345 + LCD 16x2 + Joystick Analógico)

Documentação operacional da bancada de ensaios inerciais da equipe **Ad Astra (IFSC / OBSAT)**. Este sistema representa o estágio de integração autônoma completa do projeto: **controle ativo de frequência de vibração (0 a 233 Hz) com interface física local**, permitindo operar testes de qualificação estrutural sem necessidade de computador conectado à bancada.

> 📖 **Para aprofundamento técnico em teoria de controle, equações matemáticas e algoritmos de processamento inercial, consulte a [Documentação Técnica de Engenharia (`DOCUMENTATION.md`)](./DOCUMENTATION.md).**

---

## 📌 1. Visão Geral e Recursos da Bancada

Diferente das etapas anteriores com controle manual ou via comandos pelo Monitor Serial do computador, esta versão transforma a bancada em um equipamento independente para ambiente de laboratório:

* **Operação Autônoma (IHM Integrada):** Navegação fluida por menus em Display LCD 16x2 I2C controlada por um **Joystick analógico de 2 eixos com botão de clique**.
* **Modo Padrão OBSAT em 1 Clique:** Configuração imediata do perfil oficial do edital (**230 Hz durante 60 segundos**).
* **Perfis Avançados de Ensaio (Modo Custom):**
  * **Frequência Fixa:** Parametrização livre de $10\text{ a }250\text{ Hz}$ e tempo de $15\text{ a }300\text{ s}$.
  * **Rampa 70/30:** Varredura dinâmica ascendente (70% do tempo) e descida suave (30% do tempo) para identificação de ressonâncias mecânicas da carga útil.
  * **Degraus Aleatórios (Random):** Ciclagem automática a cada 5 segundos entre patamares discretos pré-calibrados fora das frequências perigosas de ressonância da mesa.
* **Leitura Inercial em Tempo Real:** Acelerômetro digital ADXL345 amostrado a $1\text{ kHz}$ com extração de frequência por cruzamento de zero e amplitude de aceleração vertical de pico em $g$.
* **Segurança Ativa e Parada de Emergência:** Watchdog de detecção de rompimento de sensor e parada de emergência imediata ao toque de qualquer comando do joystick durante o teste.

---

## 🏗️ 2. Diagrama de Arquitetura do Sistema

```mermaid
flowchart TD
    subgraph ENERGIA["Alimentação da Bancada"]
        FONTE["Fonte Externa 12V DC (5A a 10A)"]
        BUCK["Módulo Step-Down LM2596<br/>(12V ➔ 5V DC)"]
        FONTE -->|12V Potência| BUCK
        FONTE -->|12V Barramento Potência| ESC["ESC Unidirecional (Driver BLDC)"]
    end

    subgraph CONTROLE["Módulo de Processamento Central"]
        ESP32["Microcontrolador ESP32 DevKit V1 (30 pinos)"]
        BUCK -->|5V Regulado| ESP32
    end

    subgraph IHM["Interface Homem-Máquina Local"]
        JOY["Joystick Analógico (VRx, VRy, SW)"]
        LCD["Display LCD 16x2 + Mochila I2C PCF8574"]
        JOY -->|ADC1: GPIO 34 e 35 / SW: GPIO 32| ESP32
        ESP32 -->|I2C Fast-Mode 400 kHz| LCD
    end

    subgraph SENSORIAMENTO["Malha Inercial de Realimentação"]
        ADXL["Acelerômetro MEMS ADXL345 (GY-291)"]
        ESP32 -->|I2C: GPIO 21 / 22 (1 kHz)| ADXL
    end

    subgraph ATUACAO["Conjunto Mecânico / Atuação"]
        MOTOR["Motor BLDC 1806 com Excêntrico"]
        MESA["Mesa Móvel com Suspensão por Lâminas"]
        SAT["Carga Útil / Nanossatélite CubeSat"]
        
        ESP32 -->|Sinal PWM 50 Hz (GPIO 13)| ESC
        ESC -->|Fases A, B, C| MOTOR
        MOTOR -->|Vibração Forçada| MESA
        MESA -->|Aceleração Inercial| ADXL
        MESA --> SAT
    end
```

---

## 🔌 3. Esquema Elétrico e Pinagem Completa

### 3.1 Tabela de Interligação de Pinos da ESP32 DevKit V1 (30 pinos)

| Periférico / Módulo | Pino do Módulo | Pino ESP32 | Função / Modo | Detalhes Elétricos |
| :--- | :--- | :--- | :--- | :--- |
| **Driver ESC** | Sinal PWM (Branco/Amarelo) | **GPIO 13** | Saída PWM 50 Hz | Pulso de $1000\ \mu\text{s}$ a $1750\ \mu\text{s}$ (Trava de 75%) |
| **Driver ESC** | GND Sinal (Marrom/Preto) | **GND** | Referência Comum | Unificado ao GND da ESP32 e da fonte |
| **Driver ESC** | 5V BEC (Fio Vermelho) | **NÃO CONECTAR** | Isolado (*NC*) | Evita conflito com o regulador de 5V |
| **Joystick** | VRx (Eixo X) | **GPIO 34** | Entrada Analógica | Canal ADC1_CH6 (0 a 4095) |
| **Joystick** | VRy (Eixo Y) | **GPIO 35** | Entrada Analógica | Canal ADC1_CH7 (0 a 4095) |
| **Joystick** | SW (Botão Clique) | **GPIO 32** | Entrada Digital | Habilitado com `INPUT_PULLUP` |
| **Joystick** | VCC / GND | **3V3** / **GND** | Alimentação Lógica | 3,3 V estável |
| **ADXL345** | VCC / GND | **3V3** / **GND** | Alimentação Sensor | 3,3 V (nunca alimentar em 5V!) |
| **ADXL345** | SDA / SCL | **GPIO 21** / **GPIO 22** | Barramento I2C | Compartilhado (Endereço `0x53`) |
| **ADXL345** | CS | **3V3** | Configuração | Nível alto força modo de comunicação I2C |
| **ADXL345** | SDO | **GND** | Configuração | Nível baixo define endereço I2C `0x53` |
| **Display LCD 16x2** | VCC / GND | **VIN (5V)** / **GND** | Alimentação Mochila | 5V do Step-Down para contraste nítido |
| **Display LCD 16x2** | SDA / SCL | **GPIO 21** / **GPIO 22** | Barramento I2C | Compartilhado (Endereço `0x27` ou `0x3F`) |

### 3.2 Diagrama Esquemático de Montagem Rápida

```text
 ┌──────────────────────────┐
 │  ESP32 DevKit V1 (30P)   │
 │                          │
 │  [3V3]  ─────────────────┼───────► VCC (ADXL345) & CS (ADXL345) & VCC (Joystick)
 │  [GND]  ─────────────────┼───────► GND Comum (Todos os módulos, ESC e Fonte)
 │  [VIN]  ◄────────────────┼───────  Saída +5V do Step-Down LM2596 (ou 5V USB)
 │                          │
 │  [GPIO 21] ──────────────┼───────► SDA (ADXL345 pino 5) e SDA (Display LCD pino 3)
 │  [GPIO 22] ──────────────┼───────► SCL (ADXL345 pino 6) e SCL (Display LCD pino 4)
 │                          │
 │  [GPIO 13] ──────────────┼───────► Sinal PWM da ESC (Fio fino amarelo/branco)
 │                          │
 │  [GPIO 34] ◄─────────────┼───────  VRx do Joystick (Leitura horizontal)
 │  [GPIO 35] ◄─────────────┼───────  VRy do Joystick (Leitura vertical)
 │  [GPIO 32] ◄─────────────┼───────  SW do Joystick (Pushbutton com pull-up)
 └──────────────────────────┘

 ┌──────────────────────────┐          ┌────────────────────────────────────────┐
 │   Display LCD 16x2 I2C   │          │         ESC & Motor BLDC 1806          │
 │  VCC  ◄─── +5V (VIN)     │          │  Borne 12V (+) ◄─── Linha +12V Fonte   │
 │  GND  ◄─── GND Comum     │          │  Borne 12V (-) ◄─── GND Comum Fonte    │
 └──────────────────────────┘          │  Fio Vermelho 5V BEC ◄─── ISOLADO (NC) │
                                       │  Fases A, B, C ────────► Motor BLDC    │
                                       └────────────────────────────────────────┘
```

---

## 🎛️ 4. Modos de Operação do Ensaio

| Modo | Identificação no LCD | Como Funciona | Aplicação Típica |
| :--- | :--- | :--- | :--- |
| **OBSAT** | `>OBSAT` | Ensaio rápido predefinido: **230 Hz cravados por 60 segundos**. Inicia com apenas 2 cliques no joystick. | Qualificação estrutural direta conforme o edital da competição OBSAT. |
| **CUSTOM: Fixa** | `MODO:< FIXA >` | O operador escolhe a frequência ($10\text{ a }250\text{ Hz}$) e o tempo ($15\text{ a }300\text{ s}$). A malha fechada atua para estabilizar o valor. | Calibração da bancada, ensaios de fadiga em frequência específica e verificação de amortecimento. |
| **CUSTOM: Rampa** | `MODO:< RAMPA >` | Executa rampa suave ascendente de $20\text{ Hz}$ até a frequência alvo em 70% do tempo total, seguida de desaceleração controlada nos 30% restantes. | Varredura modal (*sine sweep* aproximado) para mapear frequências naturais e ressonâncias. |
| **CUSTOM: Random** | `MODO:< RANDOM >` | Alterna a rotação a cada 5 segundos entre 7 degraus seguros: **40, 80, 110, 140, 175, 205 e 230 Hz**. | Ensaio de vibração aleatória/impacto dinâmico sem fixar o rotor nas faixas de ressonância perigosas. |

---

## 🚀 5. Guia Rápido de Operação na Bancada

### 5.1 Inicialização e Armamento da ESC
1. **Conecte a bancada:** Certifique-se de que a fonte de 12 V está ajustada (corrente limitada preventivamente entre 3 A e 5 A).
2. **Ligue a alimentação:** O LCD exibirá a tela inicial:
   ```text
   BANCADA OBSAT
    ARMANDO ESC...
   ```
3. Aguarde **3,5 segundos**: A ESP32 enviará pulso neutro de 1000 µs. A ESC emitirá os bipes acústicos de sincronismo com o motor BLDC.
4. O sistema transicionará automaticamente para o menu principal:
   ```text
    MODO DE ENSAIO 
   >OBSAT   CUSTOM 
   ```

---

### 5.2 Executando o Ensaio Padrão OBSAT (230 Hz / 1 min)
1. Com o cursor em `>OBSAT`, **pressione o botão do joystick (Clique)**.
2. O display exibirá a tela de confirmação:
   ```text
    230Hz | 1 min  
    [◄]  >[INICIAR]
   ```
3. **Pressione o clique novamente:** O ensaio iniciará imediatamente!
4. Durante a operação, acompanhe o display:
   ```text
   TEMPO: 58s  [ON]
     230.1Hz  4.82g 
   ```
   * **Linha superior:** Contagem regressiva em segundos e indicativo `[ON]`.
   * **Linha inferior:** Frequência real medida pelo ADXL345 e aceleração vertical de pico em unidades $g$.

---

### 5.3 Configurando um Ensaio Customizado (CUSTOM)
1. No menu principal, mova o joystick para a **Direita** até selecionar `>CUSTOM` e dê um **Clique**.
2. **Escolha o Perfil:** Mova para a Esquerda/Direita para alternar entre `< FIXA >`, `< RAMPA >` ou `< RANDOM >`. Mova o joystick para **Baixo** para focar na linha de botões `[◄] [►]` e dê um clique em `[►]` para avançar.
3. **Defina a Frequência Alvo:** Na linha superior, mova Esquerda/Direita para diminuir ou aumentar a frequência (passos de $5\text{ Hz}$). Desça para os botões e clique em `[►]`.
4. **Defina a Duração:** Mova Esquerda/Direita para ajustar o tempo ($15\text{ a }60\text{ s}$ em passos de 15 s; $1\text{ a }5\text{ min}$ em passos de 30 s). Desça e clique em `[►]`.
5. **Confirmação:** Revise os parâmetros no visor e clique sobre `[INICIAR]`.

---

### 5.4 Procedimento de Parada de Emergência (E-STOP)
> ⚠️ **A qualquer momento durante o ensaio (`STATE_TEST_RUNNING`), MOVER O JOYSTICK PARA QUALQUER LADO OU CLICAR NO BOTÃO CORTA O MOTOR INSTANTANEAMENTE.**

O display exibirá imediatamente:
```text
PARADA EMERGENC.
MOTOR DESLIGADO 
```
Para destravar a bancada e retornar com segurança ao menu inicial, basta dar **um clique no joystick**.

---

### 5.5 Finalização e Emissão do Relatório
Ao término do tempo programado, o motor é desligado e o display exibe:
```text
ENSAIO CONCLUIDO
>[NOVO]   [RELAT]
```
* **`[NOVO]`:** Pressione o clique para reiniciar a operação e configurar um novo ensaio.
* **`[RELAT]`:** Mova para a direita e clique para emitir a síntese do ensaio via Serial (115200 baud):
  ```text
  --- RELATÓRIO DO ENSAIO ---
  Freq. Final: 230.2 Hz
  Acel. Pico: 4.85 g
  --------------------------
  ```

---

## 📦 6. Bibliotecas Necessárias e Configuração do Ambiente

### 6.1 Bibliotecas Externas (Instalação via Arduino IDE)

Abra o **Gerenciador de Bibliotecas** na Arduino IDE através do menu **Ferramentas > Gerenciar Bibliotecas...** ou pelo atalho `Ctrl + Shift + I`:

1. **`ESP32Servo`** (por *Kevin Harrington*):
   - **Finalidade:** Aloca os timers de hardware de alta resolução do ESP32 para gerar o trem de pulsos PWM com precisão de microssegundos a 50 Hz (1000 µs a 2000 µs), garantindo armamento seguro e controle estável da ESC sem jitter.
   - **Como instalar:** Pesquise por `ESP32Servo` e instale a versão mais recente.

2. **`LiquidCrystal_I2C`** (por *Frank de Brabander* / *Marco Schwartz*):
   - **Finalidade:** Gerencia a comunicação I2C de 4 bits com o chip expansor PCF8574 do display LCD 16x2.
   - **Como instalar:** Pesquise por `LiquidCrystal_I2C` e instale a versão oficial de *Frank de Brabander*.

### 6.2 Bibliotecas Nativas (Já Inclusas no Core ESP32)

* **`Wire.h`:**
  - Biblioteca padrão de comunicação I2C nativa do Arduino Core para ESP32.
  - **Acelerômetro ADXL345:** O firmware **não** depende de bibliotecas externas de terceiros (como Adafruit). Toda a comunicação com o sensor GY-291 é executada via chamadas diretas de baixo nível aos registradores (`0x32` a `0x37`) em `Wire.h`, viabilizando a taxa de amostragem ininterrupta de **1 kHz (1000 µs)** sem latências de processamento.

### 6.3 Configuração da Placa ESP32 na Arduino IDE

1. Acesse **Arquivo > Preferências** (`Ctrl + ,`).
2. No campo **URLs do Gerenciador de Placas Adicionais**, adicione:
   ```text
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```
3. Abra o **Gerenciador de Placas** (`Ctrl + Shift + B`), busque por `esp32` (*Espressif Systems*) e clique em **Instalar**.
4. No menu **Ferramentas > Placa > esp32**, selecione:
   - **`DOIT ESP32 DEVKIT V1`** (ou `ESP32 Dev Module`).
5. Configure a velocidade do **Monitor Serial** em **`115200 baud`**.

---

## 📂 7. Arquivos Deste Ensaio

* [`04_esc_control_adxl345_lcd.ino`](./04_esc_control_adxl345_lcd.ino): Código-fonte completo com agendador cooperativo de 6 tarefas e FSM de 11 estados.
* [`DOCUMENTATION.md`](./DOCUMENTATION.md): Documentação aprofundada de engenharia, equações de controle, filtragem digital e tabela de parâmetros.
* [`README.md`](./README.md): Este guia rápido de operação, pinagem e especificações de bancada.
