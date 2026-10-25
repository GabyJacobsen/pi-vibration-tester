# ⚡ Versão 01: Atuação Monofásica e Telemetria de Aceleração (ADXL345)

Este diretório contém o projeto de hardware KiCad 10 para a bancada de ensaios vibratórios com controle de 1 motor BLDC via ESC e aquisição de aceleração em tempo real com sensor MEMS ADXL345 (módulo GY-291).

---

## 📋 Informações do Projeto

* **Arquivo de Projeto:** [`01_esc_adxl345.kicad_pro`](./01_esc_adxl345.kicad_pro)
* **Esquemático Elétrico:** [`01_esc_adxl345.kicad_sch`](./01_esc_adxl345.kicad_sch)
* **Placa de Circuito Impresso:** [`01_esc_adxl345.kicad_pcb`](./01_esc_adxl345.kicad_pcb)
* **Netlist Compilado:** [`01_esc_adxl345.net`](./01_esc_adxl345.net)
* **Pré-visualizações:**
  * [Exportação em PDF](../../exports/schematics/01_esc_adxl345.pdf)
  * [Exportação em SVG](../../exports/schematics/01_esc_adxl345.svg)

---

## 🔌 Mapeamento de Componentes e Pinos

### 1. U1 - Microcontrolador ESP32-WROOM-32 (38 pinos)
* **Alimentação:**
  * Pino 2 (`VDD` / 3V3): Barramento `+3V3`
  * Pinos 1, 15, 38, 39 (`GND`): Barramento comum `GND`
* **Controle de Atuação:**
  * Pino 30 (`IO18`): Sinal PWM para o driver ESC (Net Label `PWM_ESC`)
* **Barramento I2C:**
  * Pino 33 (`IO21`): Linha de dados I2C (Net Label `I2C_SDA`)
  * Pino 36 (`IO22`): Linha de clock I2C (Net Label `I2C_SCL`)

### 2. U2 - Módulo Acelerômetro GY-291 (ADXL345)
* **Pino 1 (VCC):** Conectado a `+3V3`
* **Pino 2 (GND):** Conectado a `GND`
* **Pino 3 (CS):** Conectado a `+3V3` *(ativação obrigatória do modo I2C no GY-291)*
* **Pino 4 (SDO):** Conectado a `GND` *(seleciona endereço I2C `0x53`)*
* **Pino 5 (SDA):** Conectado ao `IO21` da ESP32 (`I2C_SDA`)
* **Pino 6 (SCL):** Conectado ao `IO22` da ESP32 (`I2C_SCL`)
* **Pinos 7 e 8 (INT1 / INT2):** Desconectados (`No Connect`)

### 3. J1 - Conector de Alimentação Externa (12V DC)
* **Pino 1:** `+12V` (Fonte de bancada DC)
* **Pino 2:** `GND` (Referência comum do sistema)

### 4. C1 - Capacitor de Filtragem / Desacoplamento (470 µF / 25V)
* **Pino 1 (+):** Ligado à linha `+12V`
* **Pino 2 (-):** Ligado ao `GND`
* **Função:** Absorve picos de corrente causados pela comutação PWM das fases do motor no ESC.

### 5. J2 - Chicote de Controle do ESC (3 vias)
* **Pino 1 (Sinal PWM):** Ligado ao Net Label `PWM_ESC` (`IO18`)
* **Pino 2 (5V BEC):** **ISOLADO / NO CONNECT** (ESP32 alimentada exclusivamente pela USB)
* **Pino 3 (GND):** Ligado ao `GND` comum

### 6. J3 - Conector de Potência do ESC
* **Pino 1:** `+12V` (Alimentação positiva dos MOSFETs do ESC)
* **Pino 2:** `GND` (Retorno de potência)

### 7. J4 - Conector Trifásico do Motor BLDC 1806
* **Pino 1:** Fase A (`MOTOR_FASE_A`)
* **Pino 2:** Fase B (`MOTOR_FASE_B`)
* **Pino 3:** Fase C (`MOTOR_FASE_C`)

---

## ⚠️ Regras Elétricas Críticas
1. **GND Unificado:** O GND da fonte de 12V, o GND da ESP32 e o GND do módulo ADXL345 compartilham a mesma referência elétrica no esquemático para garantir estabilidade lógica no sinal de controle PWM e na comunicação I2C.
2. **Isolamento de 5V do ESC:** O pino de 5V (BEC) do chicote do ESC permanece desconectado (marcado com flag `No Connect`) para evitar retorno de corrente contra a porta USB do computador.
