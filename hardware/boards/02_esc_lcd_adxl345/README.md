# ⚡ Versão 02: Atuação Monofásica, Telemetria (ADXL345) e Display LCD 16x2 I2C

Este diretório contém o projeto de hardware KiCad 10 para a bancada de ensaios vibratórios com acionamento do motor brushless (BLDC 1806), sensoriamento inercial via acelerômetro digital ADXL345 (módulo GY-291) e interface de visualização local em tempo real via **Display LCD 16x2 I2C**.

---

## 📋 Informações do Projeto

* **Arquivo de Projeto:** [`02_esc_lcd_adxl345.kicad_pro`](./02_esc_lcd_adxl345.kicad_pro)
* **Esquemático Elétrico:** [`02_esc_lcd_adxl345.kicad_sch`](./02_esc_lcd_adxl345.kicad_sch)
* **Placa de Circuito Impresso:** [`02_esc_lcd_adxl345.kicad_pcb`](./02_esc_lcd_adxl345.kicad_pcb)
* **Netlist Compilado:** [`02_esc_lcd_adxl345.net`](./02_esc_lcd_adxl345.net)
* **Relatório ERC:** [`02_esc_lcd_adxl345-erc.rpt`](./02_esc_lcd_adxl345-erc.rpt) (**0 Erros**)
* **Pré-visualizações:**
  * [Exportação em PDF da Placa](./02_esc_lcd_adxl345.pdf)
  * [Exportação Central em PDF](../../exports/schematics/02_esc_lcd_adxl345.pdf)
  * [Exportação em SVG](./02_esc_lcd_adxl345.svg)

---

## 🔌 Mapeamento de Componentes e Pinos

### 1. U1 - Placa Microcontroladora ESP32 DevKit V1 (30 pinos)
* **Alimentação:**
  * Pino 15 (`VIN`): Conectado ao barramento `+5V` (alimentação vinda da porta USB da ESP32)
  * Pino 30 (`3V3`): Barramento regulado `+3V3` da ESP32
  * Pinos 14 e 29 (`GND`): Barramento comum `GND`
* **Controle de Atuação:**
  * Pino 22 (`GPIO18`): Sinal PWM para o driver ESC (Net Label `PWM_ESC`)
* **Barramento I2C Compartilhado:**
  * Pino 20 (`GPIO21`): Linha serial de dados (Net Label `I2C_SDA`)
  * Pino 17 (`GPIO22`): Linha serial de clock (Net Label `I2C_SCL`)
* **Pinos Não Utilizados:**
  * Pinos 1 a 13, 16, 18, 19, 21, 23 a 28 possuem diretiva `No Connect` para validação no ERC.

### 2. U2 - Módulo Acelerômetro GY-291 (ADXL345)
* **Pino 1 (VCC):** Conectado ao barramento `+3V3`
* **Pino 2 (GND):** Conectado ao barramento `GND`
* **Pino 3 (CS):** Conectado a `+3V3` *(ativação obrigatória do modo I2C no módulo GY-291)*
* **Pino 4 (SDO):** Conectado a `GND` *(define endereço I2C físico em `0x53`)*
* **Pino 5 (SDA):** Conectado ao Net Label `I2C_SDA` (`GPIO21`)
* **Pino 6 (SCL):** Conectado ao Net Label `I2C_SCL` (`GPIO22`)
* **Pinos 7 e 8 (INT1 / INT2):** Desconectados (`No Connect`)

### 3. DS1 - Display LCD 16x2 com Mochila I2C (PCF8574)
* **Pino 1 (GND):** Conectado ao barramento comum `GND`
* **Pino 2 (VCC):** Conectado ao barramento `+5V` (alimentado pelo pino `VIN` da ESP32)
* **Pino 3 (SDA):** Conectado ao Net Label `I2C_SDA` (`GPIO21`)
* **Pino 4 (SCL):** Conectado ao Net Label `I2C_SCL` (`GPIO22`)

### 4. J1 - Conector de Entrada de Potência 12V DC
* **Pino 1:** `+12V` (Fonte de bancada DC)
* **Pino 2:** `GND` (Referência de 0V)

### 5. C1 - Capacitor Eletrolítico de Filtragem (470 µF / 25V)
* **Pino 1 (+):** Ligado ao barramento `+12V`
* **Pino 2 (-):** Ligado ao barramento `GND`
* **Função:** Atenua transientes e quedas de tensão causados pela rápida comutação dos enrolamentos do motor BLDC.

### 6. J3 - Conector de Potência para a ESC
* **Pino 1:** `+12V` (Alimentação dos MOSFETs de potência do ESC)
* **Pino 2:** `GND` (Retorno de corrente de potência)

### 7. J2 - Chicote de Sinal do ESC (Servo 3 vias)
* **Pino 1 (Sinal):** Conectado ao Net Label `PWM_ESC` (`GPIO18`)
* **Pino 2 (5V BEC):** **ISOLADO / NO CONNECT** (proteção contra corrente reversa na USB da ESP32)
* **Pino 3 (GND Sinal):** Conectado ao barramento `GND` para referência comum de pulso

### 8. J4 - Saída Trifásica para Motor BLDC 1806
* **Pino 1 (Fase A):** Conectado ao Net Label `BLDC_PHASE_A`
* **Pino 2 (Fase B):** Conectado ao Net Label `BLDC_PHASE_B`
* **Pino 3 (Fase C):** Conectado ao Net Label `BLDC_PHASE_C`

---

## ⚠️ Regras Elétricas Críticas de Projeto

1. **GND Unificado:** A fonte de 12V, a ESP32, o ADXL345, o display LCD e o sinal da ESC compartilham obrigatoriamente a mesma referência equipotencial de terra no esquemático.
2. **Alimentação de 5V no Display LCD:** O display de cristal líquido opera com `+5V` derivado do pino `VIN` da ESP32. As linhas de dados I2C (`SDA`/`SCL`) comunicam-se perfeitamente com os 3,3 V da ESP32 devido aos níveis de comutação do expansor PCF8574.
3. **Isolamento de 5V do BEC da ESC:** O terminal central de 5V do chicote do ESC permanece aberto para impedir choque de tensão contra o regulador interno da ESP32 alimentada pela USB.
4. **Validação Elétrica (ERC):** Todas as fontes externas possuem diretivas `PWR_FLAG` e pinos não utilizados contam com flags `No Connect`, resultando em **0 erros** no relatório oficial do KiCad.
