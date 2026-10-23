# ⚡ Versão 04: Bancada de Testes Vibratórios Autônoma (LM2596 Buck + ESP32 + ADXL345 + LCD 16x2 + ESC)

Este diretório contém o projeto de hardware KiCad 10 para a **bancada de testes vibratórios com operação 100% autônoma**, eliminando a dependência de alimentação pela porta USB do computador por meio de um módulo conversor Step-Down Buck DC-DC LM2596 dedicado à alimentação do microcontrolador e periféricos lógicos.

---

## 📋 Informações do Projeto

* **Arquivo de Projeto:** [`04_esc_lcd_adxl345_buck.kicad_pro`](./04_esc_lcd_adxl345_buck.kicad_pro)
* **Esquemático Elétrico:** [`04_esc_lcd_adxl345_buck.kicad_sch`](./04_esc_lcd_adxl345_buck.kicad_sch)
* **Placa de Circuito Impresso:** [`04_esc_lcd_adxl345_buck.kicad_pcb`](./04_esc_lcd_adxl345_buck.kicad_pcb)
* **Netlist Compilado:** [`04_esc_lcd_adxl345_buck.net`](./04_esc_lcd_adxl345_buck.net)
* **Relatório ERC:** [`04_esc_lcd_adxl345_buck-erc.rpt`](./04_esc_lcd_adxl345_buck-erc.rpt) (**0 Erros**)
* **Pré-visualizações:**
  * [Exportação em PDF da Placa](./04_esc_lcd_adxl345_buck.pdf)
  * [Exportação Central em PDF](../../exports/schematics/04_esc_lcd_adxl345_buck.pdf)
  * [Exportação em SVG](./04_esc_lcd_adxl345_buck.svg)

---

## 🔌 Mapeamento de Componentes e Pinos

### 1. J1 - Entrada Principal de Alimentação (12V DC)
* **Pino 1 (+12V):** Conecta à linha positiva da fonte de bancada DC ou bateria 3S (com diretiva `PWR_FLAG`).
* **Pino 2 (GND):** Referência principal de terra do sistema (com diretiva `PWR_FLAG`).

### 2. C1 - Capacitor Eletrolítico de Filtragem / Desacoplamento (470 µF / 25V)
* **Pino 1 (+):** Ligado à linha `+12V`.
* **Pino 2 (-):** Ligado à linha `GND`.
* **Função:** Absorção de picos de corrente (*ripple*) gerados pelo chaveamento de alta frequência dos MOSFETs da ESC.

### 3. VR1 - Módulo Conversor Step-Down Buck DC-DC LM2596 (12V ➔ 5V 3A)
* **Pino 1 (IN+):** Alimentado diretamente pela linha `+12V`.
* **Pino 2 (IN-):** Referência de terra `GND`.
* **Pino 3 (OUT+):** Fornece tensão regulada de **`+5V`** (`power_out`) para alimentar o microcontrolador e o display LCD.
* **Pino 4 (OUT-):** Conectado ao barramento comum de `GND`.

### 4. U1 - Microcontrolador ESP32 DevKit V1 (30 pinos)
* **Alimentação:**
  * Pino 15 (`VIN`): Recebe `+5V` regulados do conversor LM2596 (dispensando a conexão do cabo USB para energia).
  * Pino 30 (`3V3`): Barramento regulado `+3V3` fornecido pelo regulador LDO interno da ESP32 (com `PWR_FLAG`).
  * Pinos 14 e 29 (`GND`): Referência equipotencial comum.
* **Comunicação I2C e Controle:**
  * Pino 20 (`GPIO21`): Linha de dados (Net Label `I2C_SDA`).
  * Pino 17 (`GPIO22`): Linha de clock (Net Label `I2C_SCL`).
  * Pino 22 (`GPIO18`): Sinal de modulação por largura de pulso (Net Label `PWM_ESC`).
* **Pinos Não Utilizados:** Todos com diretivas `No Connect` (X) para auditoria rigorosa no ERC.

### 5. U2 - Módulo Acelerômetro MEMS GY-291 (ADXL345)
* **Pino 1 (VCC) e Pino 3 (CS):** Conectados ao barramento `+3V3` *(CS em nível alto força operação no barramento I2C)*.
* **Pino 2 (GND) e Pino 4 (SDO):** Conectados a `GND` *(SDO em nível lógico baixo define endereço I2C físico `0x53`)*.
* **Pino 5 (SDA):** Conectado à rede `I2C_SDA` (`GPIO21`).
* **Pino 6 (SCL):** Conectado à rede `I2C_SCL` (`GPIO22`).
* **Pinos 7 e 8 (INT1 / INT2):** Desconectados (`No Connect`).

### 6. DS1 - Display LCD 16x2 com Interface I2C (PCF8574)
* **Pino 1 (GND):** Barramento comum `GND`.
* **Pino 2 (VCC):** Alimentado pela linha `+5V` do conversor LM2596 (proporciona alto contraste e retroiluminação nítida).
* **Pino 3 (SDA):** Conectado à rede `I2C_SDA` (`GPIO21`).
* **Pino 4 (SCL):** Conectado à rede `I2C_SCL` (`GPIO22`).

### 7. J3 - Conector de Potência da ESC
* **Pino 1:** `+12V` (Alimentação de alta corrente da ponte H trifásica).
* **Pino 2:** `GND` (Retorno de corrente de potência).

### 8. J2 - Chicote de Sinal do ESC (Servo 3 vias)
* **Pino 1 (Sinal PWM):** Conectado ao Net Label `PWM_ESC` (`GPIO18`).
* **Pino 2 (5V BEC):** **ISOLADO / NO CONNECT** (proteção contra retorno de corrente contra a linha do LM2596).
* **Pino 3 (GND):** Barramento comum de terra para fechamento da malha do pulso PWM.

### 9. J4 - Saída Trifásica para Motor BLDC 1806
* **Pino 1:** Fase A (`BLDC_PHASE_A`).
* **Pino 2:** Fase B (`BLDC_PHASE_B`).
* **Pino 3:** Fase C (`BLDC_PHASE_C`).

---

## ⚠️ Regras Elétricas Críticas e Segurança

1. **Operação Stand-Alone Segura:** A entrada única de 12 V (J1) abastece simultaneamente a eletrônica de potência da ESC e o conversor LM2596, tornando a bancada completamente autônoma para ensaios de vibração em campo ou em suporte fechado.
2. **Isolamento do BEC de 5V do ESC:** O terminal central de 5V do conector do ESC permanece estritamente isolado (flag `No Connect`). Como o circuito já conta com a linha de 5V dedicada do LM2596, colocar dois reguladores chaveados/lineares em paralelo causaria conflito térmico e queima de componentes.
3. **Ponto Estrela de Terra (Star Grounding):** Todas as referências de 0V (fonte 12V, saída do LM2596, ESP32, ADXL345, LCD e ESC) convergem para a mesma malha equipotencial no esquemático, assegurando que o ruído de chaveamento do motor não cause *glitches* na leitura I2C de 1 kHz.
4. **Validação ERC:** O circuito foi verificado com o compilador oficial do KiCad 10 e cumpre **0 erros** elétricos.
