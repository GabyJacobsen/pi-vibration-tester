# 🛰️ Bancada Vibratória Parametrizável para Nanossatélites (0–233 Hz)

[![Projeto Integrador - IFSC](https://img.shields.io/badge/IFSC-Campus_Florianópolis-green.svg)](https://www.ifsc.edu.br/)
[![Equipe Aeroespacial](https://img.shields.io/badge/Equipe-Ad_Astra-blue.svg)]()
[![Edital OBSAT](https://img.shields.io/badge/OBSAT-0_a_233_Hz-orange.svg)]()
[![Hardware ESP32](https://img.shields.io/badge/Hardware-ESP32--WROOM--32-teal.svg)]()

Repositório dedicado ao desenvolvimento do firmware, documentação e projeto eletromecânico da **Plataforma de Ensaios Vibratórios Parametrizável**, desenvolvida como **Projeto Integrador (PI)** do curso de Graduação em Engenharia Mecatrônica no Instituto Federal de Santa Catarina (IFSC) para atender às demandas de qualificação estrutural de nanossatélites (*CubeSats*) da equipe **Ad Astra** na **Olimpíada Brasileira de Satélites (OBSAT)**.

---

## 📌 Contexto e Justificativa

Conforme o edital oficial da **OBSAT (MCTI/AEB)**, os protótipos de nanossatélites (*CubeSats 1U*, *CanSats* e *PocketQubs*) devem ser submetidos a ensaios de vibração controlada na faixa de **0 a 233 Hz durante 1 minuto** para qualificação ambiental, validação de integridade estrutural, checagem de fixações mecânicas, conexões de chicotes elétricos e soldas de baterias.

A equipe **Ad Astra (IFSC)** não possui uma infraestrutura própria de testes de vibração. Este projeto preenche essa lacuna com uma bancada eletromecânica ativa, de baixo custo e controlada em malha fechada, projetada para ser facilmente replicável por outras equipes universitárias e de competição aeroespacial.

---

## 🎯 Especificações e Requisitos

* **Faixa de Frequência:** Operação contínua e varredura (*sine sweep*) de **0 a 233 Hz** (com margem de projeto de até **300 Hz**).
* **Massa de Carga Útil:** Suporte para estruturas de até **1 kg** (com base útil padrão de $100 \times 100\text{ mm}$).
* **Excitação Multiaxial Passiva:** Suporte adaptador com furações angulares para ensaios nos eixos a **45°** e **90°**.
* **Arquitetura de Atuação:** 2 Motores Brushless (BLDC) com massas excêntricas calibradas operando em **contra-rotação** (anulação de forças horizontais $F_x = 0$ e soma de forças verticais $F_z = 2F_c$).
* **Controle:** Unidade microcontroladora ESP32 com geração de sinal PWM de alta estabilidade e leitura de vibração em tempo real via acelerômetro.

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
                                             ▼ (Vibração Linear Uniaxial Pura)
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
| :--- | :--- | :--- | :--- |
| **Processamento** | ESP32-WROOM-32 | 1 un | Geração de PWM e processamento de dados em tempo real |
| **Atuação** | Motor Brushless BLDC (ex: 1806 1700KV ou RS2205) | 2 un | Operação a ~14.000 RPM (233 Hz) via desbalanceamento |
| **Potência** | Driver ESC 30A (SimonK / BLHeli) | 2 un | Controle trifásico dos motores por protocolo Servo PWM |
| **Alimentação** | Fonte de Bancada DC Regulada (12 V / 10 A a 15 A) | 1 un | Linha de potência dos drivers |
| **Sensoriamento** | Acelerômetro Digital MEMS (ADXL345) | 1 un | Aquisição de aceleração ($g$) e cálculo de vibração |
| **Mecânica** | Eixos retificados + Mancais Lineares LM8UU | 2 a 4 un | Restrição estrita a 1 Grau de Liberdade vertical |
| **Suspensão** | Molas helicoidais de compressão de aço | 4 un | Isolamento de vibração e frequência natural $f_n < 25\text{ Hz}$ |
| **Segurança** | Botão de Parada de Emergência (E-Stop) | 1 un | Corte instantâneo da linha positiva de 12 V |

---

## ⚡ Esquema de Conexão Elétrica e Cuidados Críticos

> ⚠️ **AVISO IMPORTANTE SOBRE CONEXÕES:**
> 1. **Nunca inverta a polaridade da fonte de 12 V:** Os MOSFETs dos ESCs queimarão instantaneamente.
> 2. **Inversão de rotação dos motores:** Para fazer o Motor 2 girar em sentido oposto ao Motor 1 (contra-rotação), inverta **duas das três fases** entre o ESC 2 e o motor.
> 3. **Eliminação do BEC Redundante:** Ao ligar dois ESCs na bancada com a ESP32 na USB, **isole os fios finos vermelhos (5 V)**. Em operação autônoma, use apenas um fio vermelho e isole o segundo. Dois reguladores de 5 V ligados em paralelo entram em curto de saída.
> 4. **GND Comum Obrigatório:** O GND da fonte de 12 V e o GND do ESP32 devem estar conectados para garantir a mesma referência lógica do sinal PWM.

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

## 📂 Estrutura do Repositório

O repositório é organizado de forma modular, cobrindo todas as áreas da Engenharia Mecatrônica:

```text
pi-vibration-tester/
│
├── .gitignore                         # Arquivos e diretórios ignorados pelo Git
├── platformio.ini                     # ⚙️ Configuração PlatformIO na raiz
├── README.md                          # Este documento
│
├── mechanical/                        # 📐 Subsistema Mecânico (CAD, STEP, STL 3D e desenhos 2D)
│   ├── README.md                      # Especificações da mesa, tolerâncias e mancais
│   ├── cad/                           # Arquivos editáveis 3D nativos
│   ├── step/                          # Modelos neutros STEP para visualização e usinagem
│   ├── 3d-printing/                   # Arquivos STL dos suportes de CubeSat (45° e 90°)
│   └── drawings/                      # Desenhos técnicos 2D em PDF
│
├── hardware/                          # ⚡ Subsistema Elétrico e Eletrônico
│   ├── README.md                      # Guia do chicote de potência e pinagem
│   ├── boards/                        # Projetos KiCad versionados (01_esc_adxl345 a 04_esc_lcd_adxl345_buck_buttons)
│   ├── wiring/                        # Esquema de ligações de bancada e E-Stop
│   └── exports/                       # Saídas para fabricação e docs (Gerbers, BOM, PDFs)
│
├── firmware/                          # 💻 Códigos Embarcados para ESP32
│   ├── README.md                      # Guia de compilação, upload e bibliotecas
│   ├── arduino/                       # 🟢 CÓDIGOS PARA ARDUINO IDE (Ambiente Principal)
│   │   ├── calibration-and-tests/     # Ensaios modulares de validação de bancada
│   │   │   ├── unidirectional/        # 🟢 Ensaios com ESC Unidirecional (01_manual, 02_telemetria, 03_malha_fechada)
│   │   │   └── bidirectional/         # 🔵 Ensaios com ESC Bidirecional (01_manual, 02_telemetria)
│   │   └── main_controller/           # Firmware integrado da bancada (PWM + Sweep + ADXL345)
│   └── platformio/                    # 🔵 Ambiente C++ PlatformIO (src, lib, include)
│
├── software/                          # 📊 Software de Apoio e Análise de Dados
│   ├── README.md                      # Instruções de telemetria e análise em Python
│   ├── data_acquisition/              # Script de captura serial e gravação em CSV
│   └── analysis/                      # Processamento de sinais e cálculo de FFT
│
└── docs/                              # 📚 Documentação Acadêmica e do Projeto Integrador
    ├── README.md                      # Índice dos documentos e requisitos
    ├── requirements/                  # Normas e especificações do edital OBSAT
    ├── calculations/                  # Memoriais de cálculo (molas, ressonância, massas)
    ├── reports/                       # Entregas e minutas do relatório do PI
    └── media/                         # Fotos, gráficos e mídias da bancada
```

> 💡 **Nota sobre a localização do `platformio.ini` na raiz:**  
> O arquivo `platformio.ini` é mantido propositalmente na raiz do projeto para permitir que, ao abrir o repositório no VS Code com a extensão PlatformIO instalada, o desenvolvedor possa compilar e gravar o firmware na ESP32 diretamente a partir do espaço de trabalho raiz (com um único clique no botão *Upload* ou via `pio run -t upload`), sem a necessidade de abrir pastas internas. Seus caminhos internos de compilação estão configurados para direcionar para `firmware/platformio/`.

---

## 🚀 Como Executar o Firmware

### Opção 1: Via Arduino IDE (Ambiente Principal da Equipe)

1. Instale o pacote de placas da Espressif e a biblioteca **ESP32Servo** (veja detalhes em [`firmware/README.md`](firmware/README.md)).
2. Navegue até o código desejado:
   * Para teste de ESC unidirecional básico: abra [irmware/arduino/calibration-and-tests/unidirectional/01_esc_unidirectional/01_esc_unidirectional.ino](firmware/arduino/calibration-and-tests/unidirectional/01_esc_unidirectional/01_esc_unidirectional.ino).
   * Para controle em malha fechada (ADXL345): abra [irmware/arduino/calibration-and-tests/unidirectional/03_esc_control_adxl345/03_esc_control_adxl345.ino](firmware/arduino/calibration-and-tests/unidirectional/03_esc_control_adxl345/03_esc_control_adxl345.ino).
   * Para teste de ESC bidirecional: abra [irmware/arduino/calibration-and-tests/bidirectional/01_esc_bidirectional/01_esc_bidirectional.ino](firmware/arduino/calibration-and-tests/bidirectional/01_esc_bidirectional/01_esc_bidirectional.ino).
3. Selecione a placa **ESP32 Dev Module**, garanta **Flash Mode = DIO** e taxa de **Upload = 115200**.
4. Conecte o cabo USB, clique em **Carregar** e abra o **Monitor Serial a 115200 baud**.

### Opção 2: Via PlatformIO (VS Code na Raiz)

1. Abra a pasta raiz deste repositório no VS Code.
2. Clique no ícone de visto (**`✓` Build**) na barra inferior para compilar.
3. Conecte a ESP32 e clique na seta (**`→` Upload**) para gravar.

### Comandos de Operação via Monitor Serial

* `+` : Incrementa suavemente a aceleração.
* `-` : Reduz suavemente a aceleração.
* `0` a `100` : Envia diretamente o percentual do acelerador (ex: digitar `25` e teclar Enter aplica rampa até 25%).
* `s`, `S` ou `ESPAÇO` : **PARADA DE EMERGÊNCIA**, desarmando imediatamente o sinal dos motores para o estado seguro (repouso/neutro).

---

## 👥 Autores e Equipe

* **Dupla de Projeto Integrador:** Gabrielly Jacobsen Oliveira & Laura Roesler.
* **Curso:** Graduação em Engenharia Mecatrônica — Instituto Federal de Santa Catarina (IFSC - Câmpus Florianópolis).
* **Parceria:** Equipe Aeroespacial **Ad Astra**.
