# 💻 Firmware — Plataforma de Ensaios Vibratórios

Diretório central dos códigos embarcados para o microcontrolador **ESP32-WROOM-32**, responsáveis pelo acionamento PWM dos motores brushless, rotinas de segurança, sensoriamento inercial e telemetria.

---

## 📂 Estrutura de Pastas

```text
firmware/
├── arduino/                           # 🟢 AMBIENTE PRINCIPAL (Arduino IDE)
│   ├── calibration-and-tests/         # Ensaios modulares de calibração e validação
│   │   ├── unidirectional/            # 🟢 Ensaios com ESC Unidirecional (01_manual, 02_telemetria, 03_lcd, 04_malha_fechada)
│   │   │   ├── 01_esc_unidirectional/
│   │   │   ├── 02_esc_unidirectional_adxl345/
│   │   │   ├── 03_esc_lcd_adxl345/
│   │   │   └── 04_esc_control_adxl345/
│   │   └── bidirectional/             # 🔵 Ensaios com ESC Bidirecional (Modo 3D / Ré)
│   │       ├── 01_esc_bidirectional/
│   │       └── 02_esc_bidirectional_adxl345/
│   └── main_controller/               # Firmware integrado final (Ensaio 05: FSM LCD + Plataforma Web Dual-Core)
│       ├── main_controller.ino        # Sketch principal (equivalente ao 05_main_web_controller.cpp)
│       ├── vibration_buffers.h        # Buffers RAM de série temporal e FFT 1 kHz
│       ├── web_server.h               # Servidor Wi-Fi AP+STA, DNS Captive Portal, mDNS e API REST
│       └── web_page.h                 # Interface SPA embarcada
│
└── platformio/                        # 🔵 AMBIENTE ALTERNATIVO (PlatformIO / VS Code)
    ├── platformio.ini                 # Configuração de build interna (multi-ambiente)
    ├── include/                       # Headers C++ (.h)
    ├── lib/                           # Bibliotecas locais
    ├── src/
    │   ├── 01_esc_unidirectional.cpp         # Ensaio 01: ESC Unidirecional simples
    │   ├── 02_esc_unidirectional_adxl345.cpp # Ensaio 02: ESC Unidirecional + ADXL345 I2C
    │   ├── 03_esc_lcd_adxl345.cpp            # Ensaio 03: ESC + ADXL345 + LCD 16x2 I2C
    │   ├── 04_esc_control_adxl345_lcd.cpp    # Ensaio 04: Malha Fechada + LCD + Joystick IHM
    │   └── 05_main_web_controller.cpp        # Ensaio 05 (Principal): FSM LCD + Plataforma Web Dual-Core
    └── test/                          # Testes unitários
```

---

## 🟢 1. Como Utilizar via Arduino IDE (Recomendado para a Equipe)

A Arduino IDE é o ambiente preferencial para a maioria dos desenvolvedores. Para garantir compatibilidade com o compilador da IDE, **cada pasta possui o nome idêntico ao arquivo `.ino` correspondente**.

### Pré-requisitos
1. **Pacote de Placas ESP32 instalado:**
   * URL de placas adicionais: `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
   * Placa selecionada: **ESP32 Dev Module**
2. **Bibliotecas Obrigatórias:**
   * **`ESP32Servo`** (por *Kevin Harrington* / *madhephaestus*).
   * **`LiquidCrystal_I2C`** (por *Frank de Brabander* ou *Marco Schwartz*), necessária para os ensaios com display.

### Parâmetros de Gravação Obrigatórios (Menu Ferramentas)
* **Flash Mode:** `DIO` *(CRÍTICO: não use QIO/Octal em ESP32-WROOM-32)*
* **Flash Frequency:** `80MHz` ou `40MHz`
* **Upload Speed:** `115200` (recomendado para bancada com cabos longos) ou `921600`
* **Monitor Speed:** `115200 baud`

---

## 🔵 2. Como Utilizar via PlatformIO (VS Code)

Para desenvolvedores que preferem compilar via linha de comando ou utilizar a barra de ferramentas do PlatformIO no VS Code:

* O arquivo **`platformio.ini` localizado na raiz do repositório** está configurado com suporte a múltiplos ambientes (`01_esc_unidirectional` até `05_main_web_controller`).
* **Versões disponíveis em `firmware/platformio/src/`:**
  * `01_esc_unidirectional.cpp`: Ensaio 01 (ESC Unidirecional simples).
  * `02_esc_unidirectional_adxl345.cpp`: Ensaio 02 (ESC Unidirecional + ADXL345 I2C em tempo real).
  * `03_esc_lcd_adxl345.cpp`: Ensaio 03 (ESC + ADXL345 + Display LCD 16x2 I2C).
  * `04_esc_control_adxl345_lcd.cpp`: Ensaio 04 (Malha Fechada + LCD 16x2 + Joystick IHM).
  * `05_main_web_controller.cpp` *(Padrão)*: Ensaio 05 (Controle Malha Fechada + LCD 16x2 + Plataforma Web Dual-Core).
* Permite compilar (`pio run`) e gravar (`pio run -t upload`) com facilidade selecionando o ambiente desejado.
* Consulte o guia detalhado em [`firmware/platformio/README.md`](platformio/README.md).
