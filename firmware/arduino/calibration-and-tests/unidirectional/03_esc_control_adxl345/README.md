# 🎯 Ensaio 03: Controle em Malha Fechada de Frequência (ESP32 + ESC Unidirecional + ADXL345)

Documentação técnica do firmware de **controle em malha fechada (Closed-Loop Frequency Control)** para a bancada de ensaios vibratórios de qualificação estrutural de nanossatélites da equipe **Ad Astra (IFSC / OBSAT)**.

---

## 📌 Objetivo do Código

Diferente dos ensaios anteriores que operavam em malha aberta (onde o operador definia percentuais fixos de acelerador e observava passivamente a vibração resultante), este firmware implementa um **sistema de controle ativo** capaz de:

1. **Atingir e manter uma frequência de ensaio exata** (ex.: 80 Hz, 150 Hz ou o pico de 233 Hz exigido pelo edital OBSAT), digitada diretamente pelo usuário no Monitor Serial.
2. **Compensar variações de carga e perda de rendimento:** Flutuações na tensão da fonte de 12 V sob carga, aquecimento dos enrolamentos do motor BLDC ou variações de amortecimento mecânico da suspensão são corrigidos automaticamente em tempo real.
3. **Superar com rapidez as ressonâncias mecânicas da estrutura:** Um algoritmo de **Feedforward (salto de pré-posicionamento)** calcula a estimativa de pulso necessária e salta instantaneamente sobre a faixa crítica de 20% (~50 Hz), minimizando o tempo em que a bancada fica sujeita a oscilações perigosas durante a transição.
4. **Garantir parada de segurança imediata** via comando do operador ou em caso de perda de sinal do sensor de aceleração (watchdog).

---

## ⚙️ Especificações e Parâmetros do Controle

| Parâmetro | Valor | Descrição / Justificativa |
| :--- | :--- | :--- |
| **Microcontrolador** | ESP32-WROOM-32 | Timers de alta precisão via `ESP32Servo` |
| **Tipo de ESC** | Unidirecional | Padrão Aero (1000 µs = desligado / 2000 µs = 100%) |
| **Pino PWM** | GPIO 18 | Sinal de 50 Hz (período de 20 ms) |
| **Pulso de Armamento / Mínimo** | 1000 µs | Ponto zero seguro / motor desligado |
| **Trava Física de Teto (`MAX_PULSE_SEG`)** | **1750 µs** | Limite máximo em 75% (~14.000 RPM / 233 Hz), protegendo os rolamentos e enrolamentos |
| **Faixa de Setpoint Permitida** | 30.0 Hz a 240.0 Hz | Banda útil de ensaio da bancada |
| **Banda Morta (`TOLERANCIA_HZ`)** | $\pm 2{,}0\text{ Hz}$ | Margem de estabilização que evita histerese e oscilações contínuas de ajuste (*hunting*) |
| **Período de Amostragem do Sensor** | 1000 µs (1 kHz) | Amostragem estrita pelo Teorema de Nyquist para sinais de até 233 Hz |
| **Janela da Malha de Controle** | 400 ms | Intervalo entre microajustes de PWM e exibição de telemetria |

---

## 🧠 Arquitetura do Algoritmo de Controle

O controlador combina duas estratégias complementares: **Feedforward + Feedback Proporcional Escalonado**:

```text
 [ Entrada do Usuário ] ──► ( Frequência Alvo em Hz )
                                    │
       ┌────────────────────────────┴────────────────────────────┐
       ▼                                                         ▼
 [ ETAPA 1: Feedforward ]                               [ ETAPA 2: Malha Fechada ]
 Salto inicial estimado:                                Erro = Freq_Alvo - Freq_Medida
 PWM = 1050 + (Freq * 3.0)                                       │
       │                                                         ▼
       ▼                                                Microajuste Escalonado (±1 a ±12 µs)
 [ Pulso Aplicado ao ESC ] ◄─────────────────────────────────────┘
       │
       ▼
 [ Motor BLDC + Mesa ] ──(Vibração Z)──► [ ADXL345 (1 kHz) ] ──► [ Filtro DC + Zero-Crossing ] ──► Freq_Medida
```

### 1. Etapa de Feedforward (Pré-posicionamento Rápido)
Ao receber um novo valor de frequência, a função `estimarPWM(frequenciaAlvo)` calcula a aproximação linear:
$$PWM_{\text{estimado}} = 1050 + (f_{\text{alvo}} \times 3{,}0)\quad [\mu\text{s}]$$
O motor salta imediatamente para próximo do regime de rotação de trabalho, aguarda 400 ms de acomodação inercial e transfere a regulação fina para a malha de realimentação.

### 2. Filtragem Digital e Remoção da Gravidade (Componente DC)
O sensor lê aceleração total no eixo Z ($1g$ estático + vibração oscilatória). Um filtro passa-baixas recursivo isola o componente estático:
$$\bar{Z}_k = 0{,}98 \cdot \bar{Z}_{k-1} + 0{,}02 \cdot Z_k$$
A aceleração puramente dinâmica é obtida por subtração:
$$Z_{AC} = Z_k - \bar{Z}_k$$

### 3. Extração da Frequência por Cruzamento de Zero com Histerese
Para garantir imunidade a ruídos elétricos de chaveamento dos MOSFETs do ESC e harmônicos mecânicos:
* O algoritmo aplica histerese de **$\pm 0{,}20\text{ g}$**.
* A frequência é calculada ao final de cada janela de 400 ms:
  $$f_{\text{medida}} = \frac{\text{cruzamentos} / 2}{\Delta t}$$

### 4. Malha de Ajuste Proporcional Escalonado
A cada 400 ms, se $|e| > 2{,}0\text{ Hz}$, o microajuste é dosado dinamicamente:
* **$|e| > 25\text{ Hz}$:** Passo de $\pm 12\ \mu\text{s}$ (aproximação rápida)
* **$|e| > 10\text{ Hz}$:** Passo de $\pm 6\ \mu\text{s}$
* **$|e| > 4\text{ Hz}$:** Passo de $\pm 3\ \mu\text{s}$
* **$|e| > 2\text{ Hz}$:** Passo de $\pm 1\ \mu\text{s}$ (ajuste milimétrico)

---

## 🛡️ Mecanismos de Proteção e Segurança de Bancada

1. **Watchdog de Perda de Sensor:** Se a ESP32 estiver enviando pulso $> 1200\ \mu\text{s}$ mas a frequência medida for inferior a $10\text{ Hz}$ por 4 ciclos consecutivos (~1,6 s), o firmware identifica desprendimento do sensor ou falha no cabo I2C e **desliga o motor imediatamente**, alertando: `[ALERTA DE SEGURANCA] Sensor nao detecta vibracao! Cortando motor...`.
2. **Trava Física de Teto:** O PWM nunca ultrapassa `1750 µs` (`constrain`), mesmo que o usuário solicite frequências além da capacidade nominal do motor.
3. **Parada de Emergência Instantânea:** A qualquer momento, enviar `'s'`, `'S'`, `'0'` ou a **Barra de Espaço** zera a malha e força o pulso para 1000 µs (corte do motor).

---

## 🔌 Esquema Elétrico de Montagem

```text
 [ ESP32-WROOM-32 ]                  [ Módulo GY-291 (ADXL345) ]
    3V3 (pino 2)     ───────────────►  VCC
    GND              ───────────────►  GND
    GPIO 21 (p33)    ───────────────►  SDA
    GPIO 22 (p36)    ───────────────►  SCL
    3V3              ───────────────►  CS   (Nível alto força o modo I2C)
    GND              ───────────────►  SDO  (Nível baixo define endereço 0x53)

 [ Conexões da ESC Unidirecional ]
    GPIO 18 (p30)    ───────────────►  Fio fino Amarelo/Branco (Sinal PWM)
    GND              ───────────────►  Fio fino Preto/Marrom (GND de sinal)
    (ISOLADO)        ────────────────  Fio fino Vermelho da ESC (5V BEC isolado com fita)
    Fonte 12V (Borne)───────────────►  Fios GROSSOS da ESC (Vermelho no +, Preto no GND)
```

---

## 🚀 Procedimento Recomendado de Teste na Bancada

1. **Upload e Abertura da Serial:**
   * Grave o firmware na ESP32 via Arduino IDE (placa `ESP32 Dev Module`, porta COM correta).
   * Abra o Monitor Serial configurado para **115200 baud**.

2. **Armamento:**
   * Ligue a fonte de bancada de 12 V (com limite de corrente ajustado preventivamente em 3 A a 5 A).
   * O código manterá 1000 µs durante os primeiros 3,5 segundos até os bipes característicos de armamento da ESC soarem. O monitor exibirá: `[OK] ESC ARMADO E PRONTO!`.

3. **Teste 1 — Setpoint em 80 Hz:**
   * Digite `80` e tecle Enter.
   * O motor dará um salto imediato para ~1290 µs (superando rapidamente a ressonância estrutural dos 20%), lerá a frequência pelo ADXL345 e fará microajustes até cravar entre 78 Hz e 82 Hz, exibindo o status `[ESTABILIZADO]`.

4. **Teste 2 — Setpoint em 150 Hz:**
   * Digite `150` e tecle Enter.
   * O motor saltará para ~1500 µs e estabilizará com segurança na faixa média.

5. **Teste 3 — Meta de 233 Hz (Edital OBSAT):**
   * Digite `233` e tecle Enter.
   * O sistema buscará o patamar de ~1700 a 1740 µs (~70%), estabilizando a mesa na meta exata da OBSAT sem ultrapassar a trava física de 75% (`MAX_PULSE_SEG = 1750`).

6. **Interpretação da Linha de Telemetria:**
   ```text
   Alvo: 233.0 Hz | Medida: 232.8 Hz | Acel: 4.85 g | PWM: 1722 us (72%) | Estado: [ESTABILIZADO]
   ```
   * **Alvo:** Meta desejada definida pelo usuário.
   * **Medida:** Frequência de oscilação real calculada pelo sensor.
   * **Acel:** Amplitude de aceleração dinâmica vertical de pico em $g$.
   * **PWM:** Largura do pulso atual entregue ao driver ESC em microssegundos e percentual.
   * **Estado:** `AJUSTANDO...` durante aproximação ou `[ESTABILIZADO]` ao atingir a banda morta.

7. **Parada de Segurança:** A qualquer instante, tecle a **barra de espaço** ou envie **`s`** para desligar o motor instantaneamente.
