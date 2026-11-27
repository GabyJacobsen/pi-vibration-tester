# 🚀 Guia de Desenvolvimento de Firmware com PlatformIO (VS Code)

Documentação técnica para compilação, upload e monitoramento do firmware da **Bancada Vibratória de Qualificação (0–233 Hz)** da equipe **Ad Astra (IFSC / OBSAT)** utilizando o ambiente **PlatformIO IDE** no Visual Studio Code.

---

## 📌 Ambientes e Ensaios Disponíveis

O projeto está configurado com múltiplos ambientes no `platformio.ini`, permitindo alternar de forma simples entre os ensaios de bancada:

| Ambiente (`env`) | Arquivo Fonte | Descrição | Equivalente Arduino IDE |
| :--- | :--- | :--- | :--- |
| **`01_esc_unidirectional`** | `src/01_esc_unidirectional.cpp` | Ensaio 01: Controle de RPM do ESC Unidirecional (1000–2000 µs) via Serial | [`01_esc_unidirectional.ino`](../arduino/calibration-and-tests/unidirectional/01_esc_unidirectional/01_esc_unidirectional.ino) |
| **`02_esc_unidirectional_adxl345`** | `src/02_esc_unidirectional_adxl345.cpp` | Ensaio 02: Controle PWM + Leitura I2C do ADXL345 (Freq. Hz e Aceleração Pico g) | [`02_esc_unidirectional_adxl345.ino`](../arduino/calibration-and-tests/unidirectional/02_esc_unidirectional_adxl345/02_esc_unidirectional_adxl345.ino) |
| **`03_esc_lcd_adxl345`** | `src/03_esc_lcd_adxl345.cpp` | Ensaio 03: Controle PWM + ADXL345 + Display LCD 16x2 I2C | [`03_esc_lcd_adxl345.ino`](../arduino/calibration-and-tests/unidirectional/03_esc_lcd_adxl345/03_esc_lcd_adxl345.ino) |
| **`04_esc_control_adxl345_lcd`** | `src/04_esc_control_adxl345_lcd.cpp` | Ensaio 04: Malha Fechada + LCD 16x2 + Joystick IHM | [`04_esc_control_adxl345_lcd.ino`](../arduino/calibration-and-tests/unidirectional/04_esc_control_adxl345_lcd/04_esc_control_adxl345_lcd.ino) |
| **`05_main_web_controller`** *(Padrão)* | `src/05_main_web_controller.cpp` | Ensaio 05 (Principal): Malha Fechada + LCD 16x2 + Plataforma Web Dual-Core | [`main_controller.ino`](../arduino/main_controller/main_controller.ino) |

---

## 📌 1. Estrutura do Projeto

```text
firmware/platformio/
├── .pio/                                  # Arquivos temporários e toolchains (ignorado pelo Git)
├── include/                               # Arquivos de cabeçalho (.h / .hpp)
├── lib/                                   # Bibliotecas locais do projeto
├── src/
│   ├── 01_esc_unidirectional.cpp          # Código-fonte do Ensaio 01
│   ├── 02_esc_unidirectional_adxl345.cpp  # Código-fonte do Ensaio 02
│   ├── 03_esc_lcd_adxl345.cpp             # Código-fonte do Ensaio 03
│   ├── 04_esc_control_adxl345_lcd.cpp     # Código-fonte do Ensaio 04
│   └── 05_main_web_controller.cpp         # Código-fonte do Ensaio 05 (Principal)
├── test/                                  # Testes unitários (opcional)
├── platformio.ini                         # Configuração de build multi-ambiente
└── README.md                              # Este guia de operação
```

---

## ⚙️ 2. Configuração do `platformio.ini`

O arquivo `platformio.ini` (tanto na raiz quanto em `firmware/platformio/`) utiliza diretivas `build_src_filter` para compilar exclusivamente o arquivo correspondente ao ambiente selecionado:

```ini
[platformio]
default_envs = 02_esc_unidirectional_adxl345
core_dir = .pio
globallib_dir = firmware/platformio/lib
src_dir = firmware/platformio/src
include_dir = firmware/platformio/include

[env]
platform = espressif32
board = esp32dev
framework = arduino
monitor_speed = 115200
upload_speed = 115200
board_build.flash_mode = dio
lib_deps = 
    madhephaestus/ESP32Servo@^3.0.5

; Ensaio 01: ESC Unidirecional simples
[env:01_esc_unidirectional]
build_src_filter = -<*> +<01_esc_unidirectional.cpp>

; Ensaio 02: ESC Unidirecional + ADXL345 (Leitura I2C de vibração e aceleração)
[env:02_esc_unidirectional_adxl345]
build_src_filter = -<*> +<02_esc_unidirectional_adxl345.cpp>
```

> ⚠️ **Configurações Críticas da ESP32:**
> * `board_build.flash_mode = dio`: Obrigatório para o chip ESP32-WROOM-32 (evita erro de bootloader loop).
> * `upload_speed = 115200`: Taxa segura para comunicação de bancada com cabos USB longos.

---

## ⚡ 3. Como Compilar, Gravar e Monitorar

### Pela Interface Gráfica do VS Code (Extensão PlatformIO)
1. No canto inferior esquerdo (barra azul de status), clique no ícone do **Ambiente Ativo** (ex: `Default (pi-vibration-tester)` ou `env:02_esc_unidirectional_adxl345`).
2. Escolha o ambiente desejado: `env:01_esc_unidirectional` ou `env:02_esc_unidirectional_adxl345`.
3. Utilize os botões da barra:
   * **`✓` (Build):** Compila o ensaio selecionado.
   * **`→` (Upload):** Grava o binário na ESP32 conectada via USB.
   * **`🔌` (Serial Monitor):** Abre o terminal serial a 115200 baud.

### Pelo Terminal Integrado (CLI)

| Ação | Ensaio 01 | Ensaio 02 (Padrão) |
| :--- | :--- | :--- |
| **Compilar** | `pio run -e 01_esc_unidirectional` | `pio run` *(ou `pio run -e 02_esc_unidirectional_adxl345`)* |
| **Upload** | `pio run -e 01_esc_unidirectional -t upload` | `pio run -t upload` |
| **Monitor Serial** | `pio device monitor` | `pio device monitor` |
| **Upload + Monitor** | `pio run -e 01_esc_unidirectional -t upload && pio device monitor` | `pio run -t upload && pio device monitor` |
| **Limpar Build** | `pio run -t clean` | `pio run -t clean` |

---

## 🩺 4. Dicas e Resolução de Problemas

* **Travamento em `Connecting........_____.....`:**
  * Mantenha pressionado o botão físico `BOOT` (IO0) na ESP32 por 2 segundos durante a conexão, soltando assim que iniciar a gravação.
* **Porta serial ocupada / `PermissionError`:**
  * Feche o Monitor Serial ou a Arduino IDE caso estejam abertos.
