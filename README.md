# 🛰️ Bancada Vibratória Parametrizável para Nanossatélites (0–233 Hz)

[![Projeto Integrador - IFSC](https://img.shields.io/badge/IFSC-Campus_Florianópolis-green.svg)](https://www.ifsc.edu.br/)
[![Equipe Aeroespacial](https://img.shields.io/badge/Equipe-Ad_Astra-blue.svg)]()
[![Edital OBSAT](https://img.shields.io/badge/OBSAT-0_a_233_Hz-orange.svg)]()
[![Hardware ESP32](https://img.shields.io/badge/Hardware-ESP32--WROOM--32-teal.svg)]()

Repositório dedicado ao desenvolvimento do firmware, documentação e projeto eletromecânico da **Plataforma de Ensaios Vibratórios Parametrizável**, desenvolvida como **Projeto Integrador (PI)** do curso de Graduação em Engenharia Mecatrônica no Instituto Federal de Santa Catarina (IFSC) para atender às demandas de qualificação estrutural de nanossatélites (*CubeSats*) da equipe **Ad Astra** na **Olimpíada Brasileira de Satélites (OBSAT)**.

---

## 📌 Contexto e Justificativa

Conforme o edital oficial da **OBSAT (MCTI/AEB)**, os protótipos de nanossatélites (*CubeSats 1U*, *CanSats* e *PocketQubs*) devem ser submetidos a ensaios de vibração controlada na faixa de **0 a 233 Hz durante 1 minuto** para qualificação ambiental, validação de integridade estrutural, checagem de fixações mecânicas, conexões de chicotes elétricos e soldas de baterias.

A equipe **Ad Astra (IFSC)** não possui uma infraestrutura própria de testes em laboratório. Este projeto preenche essa lacuna com uma bancada eletromecânica ativa, de baixo custo e controlada em malha fechada.

---

## 🎯 Especificações e Requisitos

* **Faixa de Frequência:** Operação contínua e varredura (*sine sweep*) de **0 a 233 Hz** (com margem de projeto de até **300 Hz**).
* **Massa de Carga Útil:** Suporte para estruturas de até **1 kg** (com base padrão de $100 \times 100\text{ mm}$).
* **Excitação Multiaxial Passiva:** Suporte adaptador com furações angulares para ensaios nos eixos a **45°** e **90°**.
* **Arquitetura de Atuação:** 2 Motores Brushless (BLDC) com massas excêntricas calibradas operando em **contra-rotação** (anulação de forças horizontais $F_x = 0$ e soma de forças verticais $F_y = 2F_c$).
* **Controle:** Unidade microcontroladora com geração de sinal PWM de alta estabilidade e leitura de vibração em tempo real via acelerômetro.

---

## 🛠️ Arquitetura do Sistema

### Diagrama Funcional em Blocos
```text
┌─────────────────────────────────────────────────────────────────────────────┐
│                            SUBSISTEMA DE ENERGIA                            │
│  [ Rede AC ] ──► [ Fonte DC 12V 10A-15A ] ──┬──► (Alimentação 12V dos ESCs) │
│                                             └──► [ Step-Down LM2596 (5V) ]  │
└────────────────────────────────────────────────────┬────────────────────────┘
                                                     ▼
┌─────────────────────────────────────────────────────────────────────────────┐
│                        SUBSISTEMA DE CONTROLE E IHM                         │
│  [ IHM: Serial / Display ] ◄──► [ Microcontrolador ESP32-WROOM-32 ]         │
│                                            │                                │
│                                            ├──► Sinal PWM (GPIO 18)         │
│                                            └──► Barramento I2C (SDA / SCL)  │
└────────────────────────────────────────────┬────────────────────────────────┘
                                             ▼
┌─────────────────────────────────────────────────────────────────────────────┐
│                      SUBSISTEMA DE POTÊNCIA E ATUAÇÃO                       │
│  [ Driver ESC 1 ] ──────(Trifásico)─────► [ Motor BLDC 1 (Sentido Horário) ]│
│  [ Driver ESC 2 ] ──────(Trifásico)─────► [ Motor BLDC 2 (Anti-horário) ]   │
└────────────────────────────────────────────┬────────────────────────────────┘
                                             ▼ (Vibração Linear Uniaxal Pura)
┌─────────────────────────────────────────────────────────────────────────────┐
│                       SUBSISTEMA ESTRUTURAL / MECÂNICO                      │
│   ┌─────────────────────────────────────────────────────────────────────┐   │
│   │ Mesa Vibratória + Suporte de Nanossatélite (Carga de até 1 kg)      │   │
│   │ Guiamento Linear: Eixos Retificados + Mancais LM8UU                 │   │
│   │ Suspensão: 4x Molas Helicoidais de Aço (Isolamento Sísmico)         │   │
│   └──────────────────────────────────┬──────────────────────────────────┘   │
│                                      ▼                                      │
│                  [ Sensor Acelerômetro Digital MEMS na Base ]               │
│                                      │                                      │
└──────────────────────────────────────┼──────────────────────────────────────┘
                                       └─► (Realimentação I2C para Malha Fechada)

```

---

## 🧰 Lista de Componentes e Hardware

| Subsistema | Componente | Quantidade | Descrição / Função |
| --- | --- | --- | --- |
| **Processamento** | ESP32-WROOM-32 | 1 un | Geração de PWM e processamento de dados em tempo real |
| **Atuação** | Motor Brushless BLDC (ex: 1806 1700KV ou RS2205) | 2 un | Operação a ~14.000 RPM (233 Hz) via desbalanceamento |
| **Potência** | Driver ESC 30A (SimonK / BLHeli) | 2 un | Controle trifásico dos motores por protocolo Servo PWM |
| **Alimentação** | Fonte de Bancada DC Regulada (12 V / 10 A a 15 A) | 1 un | Linha de potência dos drivers |
| **Sensoriamento** | Acelerômetro Digital MEMS (MPU6050 ou ADXL345) | 1 un | Aquisição de aceleração ($g$) e FFT para realimentação |
| **Mecânica** | Eixos retificados + Mancais Lineares LM8UU | 2 a 4 un | Restrição estrita a 1 Grau de Liberdade vertical |
| **Suspensão** | Molas helicoidais de compressão de aço | 4 un | Isolamento de vibração e frequência natural < 25 Hz |
| **Segurança** | Botão de Parada de Emergência (E-Stop) | 1 un | Corte instantâneo da linha de 12 V |

---

## ⚡ Esquema de Conexão Elétrica e Cuidados Críticos

> ⚠️ **AVISO IMPORTANTE SOBRE CONEXÕES:**
> 1. **Nunca inverta a polaridade da fonte de 12 V:** Os MOSFETs do ESC queimarão imediatamente.
> 2. **Inversão de rotação dos motores:** Para fazer o Motor 2 girar em sentido oposto ao Motor 1 (contra-rotação), inverta **duas das três fases** entre o ESC 2 e o motor.
> 3. **Eliminação do BEC Redundante:** Ao ligar dois ESCs na bancada, corte ou retire o **fio fino vermelho (5 V)** do conector de sinal do **segundo ESC**. Dois reguladores de 5 V ligados em paralelo entram em curto de saída.
> 4. **GND Comum Obrigatório:** O GND da fonte de bancada de 12 V e o GND do ESP32 devem estar conectados para garantir a mesma referência lógica do sinal PWM.
> 
> 

```text
 [ Fonte 12V Bancada ]
    (+) Vermelho ───────────► Fio GROSSO Vermelho dos 2x ESCs
    (-) Preto    ───────────► Fio GROSSO Preto dos 2x ESCs  ═══► [ GND do ESP32 ]
                                   │
                                   ▼
 [ ESP32-WROOM ]             [ ESCs 1 e 2 ] ═══════════ (3 Fases) ════► [ 2x Motores BLDC ]
    GND          ───────────► Fio FINO Preto/Marrom (GND)
    GPIO 18      ───────────► Fio FINO Branco/Amarelo (Sinal PWM ligado em paralelo)
   (NÃO CONECTAR)             Fio FINO Vermelho do ESC 2 ─────────────► [ISOLADO COM FITA]

```

---

## 💻 Estrutura do Repositório

```text
├── docs/                      # Esquemas elétricos, fotos da bancada e diagramas CAD
├── firmware/
│   ├── platformio.ini         # Configuração de build (para PlatformIO)
│   └── src/
│       └── main.cpp           # Código-fonte principal de controle em C/C++
├── scripts/                   # Scripts auxiliares (ex: leitura serial e FFT em Python)
├── .gitignore                 # Arquivos ignorados pelo Git (.pio, build, etc.)
└── README.md                  # Este documento

```

---

## 🚀 Como Executar o Firmware

### Pré-requisitos

* [Arduino IDE](https://www.arduino.cc/en/software?utm_source=gemini) ou [VS Code com extensão PlatformIO](https://platformio.org/?utm_source=gemini).
* Biblioteca **ESP32Servo** instalada no ambiente.

### Configuração na Arduino IDE

1. Vá em **Ferramentas > Placa > esp32** e selecione **ESP32 Dev Module**.
2. Conecte o cabo USB ao computador e selecione a porta COM correta.
3. Abra o arquivo principal e realize o upload com velocidade de upload em `921600` ou `115200`.
4. Abra o **Monitor Serial** ajustado para **115200 baud**.

### Comandos de Operação via Monitor Serial

* `+` : Incrementa a aceleração em passos suaves (~2,5%).
* `-` : Reduz a aceleração em passos suaves (~2,5%).
* `0` a `100` : Envia diretamente o percentual do acelerador (ex: digitar `25` e teclar Enter aplica rampa até 25%).
* `ESPAÇO` ou `s` : **Parada de Emergência**, desarmando imediatamente o sinal dos motores para 1000 µs (0%).

---

## 👥 Autores e Equipe

* **Dupla de Projeto Integrador:** Gabrielly Jacobsen Oliveira & Laura Roesler.
* **Orientação:** Professores orientadores do curso de Engenharia / Mecatrônica — IFSC Florianópolis.
* **Instituição:** Instituto Federal de Educação, Ciência e Tecnologia de Santa Catarina (IFSC).
* **Parceria:** Equipe Aeroespacial **Ad Astra**.

