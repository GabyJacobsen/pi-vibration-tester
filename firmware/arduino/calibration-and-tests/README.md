# 🧪 Ensaios Modulares e Códigos de Calibração (Arduino IDE)

Este diretório reúne os firmwares incrementais desenvolvidos para teste, calibração, sensoriamento e controle dos motores brushless (BLDC 1806) e drivers ESC da **Bancada de Ensaios Vibratórios (0–233 Hz)** da equipe **Ad Astra (IFSC / OBSAT)**.

---

## 📂 Organização por Arquitetura de ESC

Os ensaios estão divididos em duas categorias para manter o desenvolvimento focado e organizado:

```text
calibration-and-tests/
├── unidirectional/                         # 🟢 FLUXO PRINCIPAL (ESC Unidirecional / Padrão Aero)
│   ├── 01_esc_unidirectional/             # 1. Acionamento manual em malha aberta (1000 a 2000 µs)
│   ├── 02_esc_unidirectional_adxl345/     # 2. Malha aberta + Telemetria de aceleração em tempo real (1 kHz)
│   ├── 03_esc_lcd_adxl345/                # 3. Telemetria local com Display LCD 16x2 I2C no barramento compartilhado
│   └── 04_esc_control_adxl345/            # 4. CONTROLE EM MALHA FECHADA (Feedforward + Feedback de frequência)
│
└── bidirectional/                          # 🔵 REFERÊNCIA E ESTUDO (ESC Bidirecional / Modo 3D)
    ├── 01_esc_bidirectional/              # 1. Acionamento manual bidirecional (Neutro em 1500 µs, ré e frente)
    └── 02_esc_bidirectional_adxl345/      # 2. Bidirecional + Telemetria de vibração via ADXL345
```

---

## 🟢 1. Ensaios com ESC Unidirecional (Fluxo Oficial do Projeto)

Utiliza drivers ESC com sinal convencional de aeromodelo:
* **Faixa de Trabalho:** 1000 µs (0% / parado) a 2000 µs (100% / máxima rotação).
* **Trava de Segurança Física:** 1750 µs (~75% de acelerador / ~14.000 RPM / 233 Hz).

| Ensaio | Código Principal | Objetivo / Funcionalidade |
| :--- | :--- | :--- |
| **01** | [`01_esc_unidirectional.ino`](unidirectional/01_esc_unidirectional/01_esc_unidirectional.ino) | Validação do protocolo PWM (50 Hz na GPIO 18), rotina de armamento e comandos seriais (+, -, 0 a 100%). |
| **02** | [`02_esc_unidirectional_adxl345.ino`](unidirectional/02_esc_unidirectional_adxl345/02_esc_unidirectional_adxl345.ino) | Integração do sensor MEMS ADXL345 (GY-291) a 1 kHz via I2C Fast Mode (400 kHz), medindo frequência e amplitude em $g$. |
| **03** | [`03_esc_lcd_adxl345.ino`](unidirectional/03_esc_lcd_adxl345/03_esc_lcd_adxl345.ino) | **Interface visual local (LCD 16x2 I2C):** telemetria de PWM, frequência e aceleração de pico exibida na bancada com atualização periódica desacoplada. |
| **04** | [`04_esc_control_adxl345_lcd.ino`](unidirectional/04_esc_control_adxl345_lcd/04_esc_control_adxl345_lcd.ino) | **Sistema autônomo com IHM (LCD + Joystick) e controle ativo em malha fechada:** seleção de modo (OBSAT, Fixo, Rampa 70/30, Random) com operação sem computador, watchdog e parada de emergência física. |

---

## 🔵 2. Ensaios com ESC Bidirecional (Modo 3D / Ré)

Mantidos para documentação de arquitetura caso a bancada adote drivers com frenagem ativa ou reversão de sentido por software:
* **Ponto Neutro (Motor Parado):** 1500 µs.
* **Faixa de Trabalho:** 1000 µs (100% Ré) a 2000 µs (100% Frente).

| Ensaio | Código Principal | Objetivo / Funcionalidade |
| :--- | :--- | :--- |
| **01** | [`01_esc_bidirectional.ino`](bidirectional/01_esc_bidirectional/01_esc_bidirectional.ino) | Rotina de armamento com envio obrigatório de 1500 µs no boot e controle gradual de ré/neutro/frente. |
| **02** | [`02_esc_bidirectional_adxl345.ino`](bidirectional/02_esc_bidirectional_adxl345/02_esc_bidirectional_adxl345.ino) | Acionamento bidirecional com aquisição contínua do acelerômetro digital. |

---

## ⚠️ Regra de Compilação na Arduino IDE
Para abrir qualquer um dos códigos sem mensagens de erro da Arduino IDE:
* Abra diretamente o arquivo `.ino` navegando até sua respectiva pasta.
* Exemplo: para o controle em malha fechada com IHM, abra [`unidirectional/04_esc_control_adxl345_lcd/04_esc_control_adxl345_lcd.ino`](unidirectional/04_esc_control_adxl345_lcd/04_esc_control_adxl345_lcd.ino).
