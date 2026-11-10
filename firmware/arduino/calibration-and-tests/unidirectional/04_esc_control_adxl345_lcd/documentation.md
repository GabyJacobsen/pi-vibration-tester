# 📘 Documentação Técnica de Engenharia: Firmware de Controle e IHM v2.0
## Bancada Inercial de Vibração Parametrizável (0 a 233 Hz) — OBSAT / Ad Astra (IFSC)

Este documento apresenta a análise técnica aprofundada, formulações matemáticas, arquitetura de software e decisões de engenharia implementadas no firmware [`04_esc_control_adxl345_lcd.ino`](./04_esc_control_adxl345_lcd.ino).

---

## 🧭 Índice
1. [Visão Geral da Arquitetura](#1-visão-geral-da-arquitetura)
2. [Máquina de Estados Finita (FSM)](#2-máquina-de-estados-finita-fsm)
3. [Dinâmica de Controle em Malha Fechada](#3-dinâmica-de-controle-em-malha-fechada)
4. [Processamento Digital de Sinais Inerciais (ADXL345)](#4-processamento-digital-de-sinais-inerciais-adxl345)
5. [Interface Homem-Máquina (IHM) e Filtragem do Joystick](#5-interface-homem-máquina-ihm-e-filtragem-do-joystick)
6. [Mecanismos de Segurança, Watchdogs e Failsafes](#6-mecanismos-de-segurança-watchdogs-e-failsafes)
7. [Tabela de Constantes Críticas e Parâmetros](#7-tabela-de-constantes-críticas-e-parâmetros)

---

## 1. Visão Geral da Arquitetura

O firmware opera sob um **Agendador Cooperativo de Tempo Real Não Bloqueante** (*Non-blocking Cooperative Scheduler*) estruturado no `loop()` principal. Ele divide o processamento da ESP32 em **seis tarefas cíclicas desacopladas por temporizadores (`micros()` e `millis()`)**, garantindo determinismo temporal rígido sem uso de delays bloqueantes:

```mermaid
flowchart TD
    subgraph Sched["Agendador Cooperativo no loop()"]
        T1["Tarefa 1: 1 kHz (1000 µs)<br/>Amostragem I2C ADXL345"]
        T2["Tarefa 2: 5 Hz (200 ms)<br/>Janela Zero-Crossing & Pico g"]
        T3["Tarefa 3: 10 Hz (100 ms)<br/>Malha de Controle da ESC"]
        T4["Tarefa 4: 1 Hz (1000 ms)<br/>Contador Regressivo & Patamares"]
        T5["Tarefa 5: 25 Hz (40 ms)<br/>Varredura Joystick & FSM"]
        T6["Tarefa 6: Event-Driven<br/>Renderização do LCD 16x2"]
    end

    T1 --> T2
    T2 --> T3
    T3 -->|Ajuste PWM| ESC["Driver ESC (GPIO 13)"]
    T4 --> T3
    T5 -->|Comandos IHM| FSM["Máquina de Estados Finita"]
    FSM -->|Sinaliza Atualização| T6
    T6 --> LCD["Display LCD 16x2 (I2C)"]
```

---

## 2. Máquina de Estados Finita (FSM)

A navegação e a operação do sistema são coordenadas por uma Máquina de Estados Finita com 11 estados discretos (`enum FsmState`), eliminando condições de corrida entre os periféricos.

```mermaid
stateDiagram-v2
    [*] --> STATE_BOOT_SPLASH : Boot ESP32
    STATE_BOOT_SPLASH --> STATE_MENU_MAIN : ESC Armada (3,5 s)
    
    STATE_MENU_MAIN --> STATE_OBSAT_CONFIRM : Seleciona OBSAT
    STATE_MENU_MAIN --> STATE_CUSTOM_SELECT_MODE : Seleciona CUSTOM
    
    STATE_OBSAT_CONFIRM --> STATE_MENU_MAIN : Botão Voltar [◄]
    STATE_OBSAT_CONFIRM --> STATE_TEST_RUNNING : Botão [INICIAR] (230 Hz / 60 s)

    STATE_CUSTOM_SELECT_MODE --> STATE_MENU_MAIN : Botão Voltar [◄]
    STATE_CUSTOM_SELECT_MODE --> STATE_CUSTOM_RANDOM_CONFIRM : Modo RANDOM selecionado
    STATE_CUSTOM_SELECT_MODE --> STATE_CUSTOM_FREQ_SET : Modo FIXA ou RAMPA selecionado

    STATE_CUSTOM_FREQ_SET --> STATE_CUSTOM_SELECT_MODE : Botão [◄]
    STATE_CUSTOM_FREQ_SET --> STATE_CUSTOM_TIME_SET : Botão [►] (Frequência definida)

    STATE_CUSTOM_TIME_SET --> STATE_CUSTOM_FREQ_SET : Botão [◄]
    STATE_CUSTOM_TIME_SET --> STATE_CUSTOM_CONFIRM : Botão [►] (Duração definida)

    STATE_CUSTOM_CONFIRM --> STATE_CUSTOM_TIME_SET : Botão [◄]
    STATE_CUSTOM_CONFIRM --> STATE_TEST_RUNNING : Botão [INICIAR]

    STATE_CUSTOM_RANDOM_CONFIRM --> STATE_CUSTOM_SELECT_MODE : Botão [◄]
    STATE_CUSTOM_RANDOM_CONFIRM --> STATE_TEST_RUNNING : Botão [INICIAR]

    STATE_TEST_RUNNING --> STATE_TEST_FINISHED : Tempo esgotado (remainingTime = 0)
    STATE_TEST_RUNNING --> STATE_EMERGENCY_STOP : Movimento Joystick / Clique / Watchdog Sensor

    STATE_TEST_FINISHED --> STATE_MENU_MAIN : Botão [NOVO]
    STATE_TEST_FINISHED --> STATE_TEST_FINISHED : Botão [RELAT] (Emite telemetria Serial)

    STATE_EMERGENCY_STOP --> STATE_MENU_MAIN : Clique no Joystick
```

### Detalhamento dos Estados:

| Estado | Descrição Funcional | Ação do Motor |
| :--- | :--- | :--- |
| `STATE_BOOT_SPLASH` | Inicialização dos periféricos e armamento acústico da ESC. | Força `MIN_PULSE = 1000 µs` por 3,5 s |
| `STATE_MENU_MAIN` | Menu inicial para escolha entre ensaio rápido OBSAT ou CUSTOM. | Desligado (`1000 µs`) |
| `STATE_OBSAT_CONFIRM` | Tela de confirmação direta do teste padrão OBSAT (230 Hz por 60 s). | Desligado |
| `STATE_CUSTOM_SELECT_MODE` | Seleção do perfil dinâmico: `FIXA`, `RAMPA` ou `RANDOM`. | Desligado |
| `STATE_CUSTOM_FREQ_SET` | Ajuste da frequência alvo ($10\text{ a }250\text{ Hz}$, incrementos de $5\text{ Hz}$). | Desligado |
| `STATE_CUSTOM_TIME_SET` | Ajuste da duração do ensaio ($15\text{ a }300\text{ s}$, incrementos de $15/30\text{ s}$). | Desligado |
| `STATE_CUSTOM_CONFIRM` | Revisão dos parâmetros configurados antes do acionamento. | Desligado |
| `STATE_CUSTOM_RANDOM_CONFIRM` | Revisão e confirmação do teste randômico por patamares seguros. | Desligado |
| `STATE_TEST_RUNNING` | Execução ativa da malha fechada, temporização regressiva e telemetria. | **PWM ativo regulado pela malha** |
| `STATE_TEST_FINISHED` | Conclusão do tempo de ensaio; disponibiliza exportação do relatório. | Desligado (`1000 µs`) |
| `STATE_EMERGENCY_STOP` | Corte imediato por comando do operador ou desconexão do sensor. | **Corte forçado (`1000 µs`)** |

---

## 3. Dinâmica de Controle em Malha Fechada

A malha de controle é executada a cada $100\text{ ms}$ ($10\text{ Hz}$) dentro da função `processarMalhaControle()`. Ela divide-se em três etapas:

### 3.1 Geração de Setpoint Dinâmico conforme o Modo

1. **Modo Fixo (`MODE_FIXA` e ensaio OBSAT):**
   $$f_{\text{setpoint}}(t) = f_{\text{alvo}}$$

2. **Modo Rampa (`MODE_RAMPA` — Perfil 70/30):**
   Projetado para varredura de ressonâncias estruturais sem submeter o satélite a variações abruptas de aceleração:
   * **Fase Ascendente ($0 \le t \le 0{,}70 \cdot T_{\text{total}}$):**
     $$f_{\text{setpoint}}(t) = 20 + (f_{\text{alvo}} - 20) \times \left(\frac{t}{0{,}70 \cdot T_{\text{total}}}\right)$$
   * **Fase Descendente Suave ($0{,}70 \cdot T_{\text{total}} < t \le T_{\text{total}}$):**
     $$f_{\text{setpoint}}(t) = f_{\text{alvo}} \times \left(1 - \frac{t - 0{,}70 \cdot T_{\text{total}}}{0{,}30 \cdot T_{\text{total}}}\right)$$

3. **Modo Randômico (`MODE_RANDOM`):**
   Comuta o setpoint a cada **5 segundos** ciclando entre patamares discretos calibrados fora das bandas de ressonância perigosas da bancada:
   $$\mathcal{P} = \{40,\ 80,\ 110,\ 140,\ 175,\ 205,\ 230\}\text{ Hz}$$

### 3.2 Algoritmo Integrativo em Malha Fechada (Soft-Start)

Diferente da versão anterior que utilizava um salto instantâneo de *feedforward* (`estimarPWM()`), esta versão adota uma aproximação integradora progressiva com partida suave (*soft-start*):

1. **Vencimento da Inércia Estática:**  
   Se o pulso atual for menor que `START_PULSE = 1080 µs`, ele salta imediatamente para 1080 µs, garantindo rotação inicial confiável dos enrolamentos do motor BLDC 1806 sem solavancos.
2. **Cálculo do Erro de Rastreamento:**  
   $$e(k) = f_{\text{setpoint}}(k) - f_{\text{medida}}(k)$$
3. **Ajuste Escalonado com Banda Morta (*Deadband*):**  
   * **$|e(k)| \le 2{,}0\text{ Hz}$:** Pulso inalterado (evita oscilação contínua ou *hunting* provocado por ruído mecânico da mesa).
   * **$e(k) > +15{,}0\text{ Hz}$:** $PWM_{k} = PWM_{k-1} + 4\ \mu\text{s}$ (Rampa de subida rápida: $+40\ \mu\text{s/s}$).
   * **$0 < e(k) \le +15{,}0\text{ Hz}$:** $PWM_{k} = PWM_{k-1} + 1\ \mu\text{s}$ (Convergência fina: $+10\ \mu\text{s/s}$).
   * **$e(k) < -15{,}0\text{ Hz}$:** $PWM_{k} = PWM_{k-1} - 4\ \mu\text{s}$ (Frenagem rápida: $-40\ \mu\text{s/s}$).
   * **$-15{,}0\text{ Hz} \le e(k) < 0$:** $PWM_{k} = PWM_{k-1} - 1\ \mu\text{s}$ (Redução fina: $-10\ \mu\text{s/s}$).
4. **Saturação de Segurança:**  
   $$PWM = \text{constrain}(PWM,\ MIN\_PULSE,\ MAX\_PULSE\_SEG)$$

---

## 4. Processamento Digital de Sinais Inerciais (ADXL345)

### 4.1 Amostragem e Interface I2C
* **Taxa de Aquisição:** $1000\text{ µs}$ ($1\text{ kHz}$ estrito, via verificação contínua de `micros()`).
* **Barramento I2C:** Configurado a $400\text{ kHz}$ (*Fast-Mode*) nos pinos GPIO 21 (SDA) e GPIO 22 (SCL).
* **Taxa Interna do Sensor (ODR):** Registrador `BW_RATE (0x2C) = 0x0E` ($1600\text{ Hz}$), evitando aliasing no conversor ADC interno do sensor.
* **Resolução:** Registrador `DATA_FORMAT (0x31) = 0x0B` ($\pm 16\text{ g}$ Full Resolution, com sensibilidade nominal constante de $3{,}90625\text{ mg/LSB}$).

### 4.2 Desacoplamento da Gravidade (Componente DC)
O sensor instalado verticalmente mede a soma da gravidade terrestre ($+1\text{ g}$) com a oscilação inercial gerada pelo excêntrico desbalanceado. Um filtro passa-baixas recursivo de 1ª ordem (*exponential moving average*) isola a linha de base estática:

$$\bar{Z}_k = 0{,}99 \cdot \bar{Z}_{k-1} + 0{,}01 \cdot Z_k$$

A vibração dinâmica pura ($Z_{AC}$) é extraída por cancelamento de nível médio:

$$Z_{AC}(k) = Z_k - \bar{Z}_k$$

### 4.3 Detecção de Frequência por Cruzamento de Zero com Histerese
Para eliminar disparos espúrios provocados pelo ruído de comutação dos enrolamentos do motor e vibrações secundárias da armação:
* **Limiar de Histerese:** $\pm 0{,}15\text{ g}$.
* O estado do sinal transiciona para $+1$ apenas quando $Z_{AC} > +0{,}15\text{ g}$, e transiciona para $-1$ quando $Z_{AC} < -0{,}15\text{ g}$. Cada transição válida incrementa o contador `cruzamentosZero`.

### 4.4 Janela de Integração e Cálculo de Amplitude
A cada $200\text{ ms}$ (taxa de atualização de $5\text{ Hz}$), o firmware consolida as grandezas:

$$f_{\text{medida}} = \frac{\text{cruzamentosZero} / 2}{\Delta t_{\text{janela}}}$$

$$a_{\text{pico}} = \frac{Z_{\max} - Z_{\min}}{2}\quad [\text{g}]$$

---

## 5. Interface Homem-Máquina (IHM) e Filtragem do Joystick

A IHM foi concebida para permitir autonomia completa na bancada, dispensando conexão permanente via computador ou cabo USB durante ensaios estruturais.

### 5.1 Filtragem da Zona Morta do Joystick
Os eixos do potenciômetro analógico (lidos via ADC1 de 12 bits: $0\text{ a }4095$) sofrem vibração física durante a operação do ensaio. O firmware implementa:
1. **Limiares de Zona Neutra:**  
   $JOY\_THRESHOLD\_LOW = 1000$ e $JOY\_THRESHOLD\_HIGH = 3000$.
2. **Histerese Anti-Repetição (`joyLocked`):**  
   Quando o joystick é deslocado, a variável `joyLocked` é ativada. Um novo comando só é aceito após a haste retornar à janela central relaxada ($1300 < \text{ADC} < 2700$).
3. **Clique do Pushbutton:**  
   Pino GPIO 32 configurado com `INPUT_PULLUP` e debounce de hardware/software de $20\text{ ms}$.

### 5.2 Desacoplamento Temporal do Display LCD 16x2
O envio de strings via barramento I2C para a mochila PCF8574 consome tempo de CPU precioso que poderia gerar *jitter* na amostragem inercial de 1 kHz. Por isso:
* A função `atualizarTelaLCD()` só é executada quando a flag booleana `precisaAtualizarLCD == true`.
* Atualizações de tela ocorrem unicamente por evento de navegação ou ao fechamento da janela de 200 ms durante ensaios ativos.
* A linha 1 do LCD exibe o cronômetro decrescente e status; a linha 2 exibe em caracteres dedicados a frequência medida em Hz e a aceleração de pico em g.

---

## 6. Mecanismos de Segurança, Watchdogs e Failsafes

1. **Parada de Emergência Ativa pelo Operador:**  
   Durante o ensaio (`STATE_TEST_RUNNING`), **qualquer movimento do joystick** em qualquer direção ou **qualquer clique no botão** comuta instantaneamente para `STATE_EMERGENCY_STOP` e zera o PWM para 1000 µs.
2. **Watchdog de Perda de Sensor Inercial:**  
   Se o motor estiver com comando de rotação ($PWM > START\_PULSE + 30\text{ µs} = 1110\text{ µs}$), mas a frequência medida permanecer $\le 3{,}0\text{ Hz}$ por mais de **1500 ms**, o sistema conclui que houve ruptura de chicote, desprendimento do ADXL345 ou travamento do barramento I2C, desligando a ESC imediatamente com a mensagem `"ERRO NO SENSOR!"`.
3. **Armamento Controlado da ESC:**  
   No boot, o sistema força pulso neutro de 1000 µs por 3,5 segundos, garantindo a sequência de sincronismo acústico dos enrolamentos do motor antes de permitir acesso aos menus.
4. **Teto Superior de PWM (`MAX_PULSE_SEG`):**  
   Todos os cálculos matemáticos passam pela função `constrain(pulso, MIN_PULSE, MAX_PULSE_SEG)`.

---

## 7. Tabela de Constantes Críticas e Parâmetros

| Constante | Valor Atual no Código | Função no Sistema |
| :--- | :--- | :--- |
| `MIN_PULSE` | `1000 µs` | Pulso de desligamento e armamento neutro da ESC |
| `START_PULSE` | `1080 µs` | Pulso inicial mínimo para vencer inércia estática |
| `MAX_PULSE_SEG` | `1750 µs` | Limite de segurança de saturação superior de PWM (75% / 233 Hz) |
| `ADXL345_BW_RATE` | `0x0E (1600 Hz)` | Taxa interna de conversão do acelerômetro |
| `ADXL345_DATA_FORMAT` | `0x0B (±16g)` | Escala total de aceleração com resolução de 3,9 mg/LSB |
| `JOY_THRESHOLD_LOW` | `1000` | Limiar inferior do ADC do joystick |
| `JOY_THRESHOLD_HIGH` | `3000` | Limiar superior do ADC do joystick |
| `patamaresRandom[7]` | `{40, 80, 110, 140, 175, 205, 230}` | Frequências de teste em degrau no modo RANDOM |
| Intervalo Amostragem | `1000 µs (1 kHz)` | Respeito estrito ao critério de Nyquist para 233 Hz |
| Janela Zero-Crossing | `200 ms (5 Hz)` | Consolidação da frequência e aceleração de pico |
| Período da Malha | `100 ms (10 Hz)` | Execução do algoritmo integrador de controle de rotação |
