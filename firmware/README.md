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
│   └── main_controller/               # Firmware integrado final (PWM + varredura 0-233 Hz + ADXL345)
│
└── platformio/                        # 🔵 AMBIENTE ALTERNATIVO (PlatformIO / VS Code)
    ├── platformio.ini                 # Configuração de build interna
    ├── include/                       # Headers C++ (.h)
    ├── lib/                           # Bibliotecas locais
    ├── src/main.cpp                   # Código-fonte em C++ padrão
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

* O arquivo **`platformio.ini` localizado na raiz do repositório** já está configurado para apontar diretamente para `firmware/platformio/src/main.cpp`.
* **Versão atual em `firmware/platformio/src/main.cpp`:** Corresponde ao **Ensaio 01 (ESC Unidirecional)**, adaptado para C++ padrão com inclusão de `<Arduino.h>` e protótipos de função.
* Isso permite compilar (`pio run`) e gravar (`pio run --target upload`) **diretamente da pasta raiz do projeto**, sem necessidade de navegar para subdiretórios.
* Consulte o guia detalhado em [`firmware/platformio/README.md`](platformio/README.md).
