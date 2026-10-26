# ⚡ Versão 04: Bancada de Testes Vibratórios com IHM Autônoma (Chave KCD1 + LM2596 + Joystick + ESP32 + ADXL345 + LCD + ESC)

Este diretório contém o projeto de hardware KiCad 10 para a **bancada de testes vibratórios autônoma completa (Versão de Produção / Ensaio 04)**. Esta versão integra a chave geral liga/desliga tipo gangorra (KCD1), a subestação de regulação DC-DC (LM2596), o módulo Joystick analógico de 2 eixos com pushbutton para navegação nos menus sem necessidade de computador, o acelerômetro ADXL345 (1 kHz), o display LCD 16x2 I2C e o estágio de acionamento do motor BLDC via ESC.

---

## 📋 Informações do Projeto

* **Arquivo de Projeto:** [`04_esc_lcd_adxl345_buck_buttons.kicad_pro`](./04_esc_lcd_adxl345_buck_buttons.kicad_pro)
* **Esquemático Elétrico:** [`04_esc_lcd_adxl345_buck_buttons.kicad_sch`](./04_esc_lcd_adxl345_buck_buttons.kicad_sch)
* **Placa de Circuito Impresso:** [`04_esc_lcd_adxl345_buck_buttons.kicad_pcb`](./04_esc_lcd_adxl345_buck_buttons.kicad_pcb)
* **Netlist Compilado:** [`04_esc_lcd_adxl345_buck_buttons.net`](./04_esc_lcd_adxl345_buck_buttons.net)
* **Relatório ERC do Esquemático:** [`04_esc_lcd_adxl345_buck_buttons-erc.rpt`](./04_esc_lcd_adxl345_buck_buttons-erc.rpt) (**0 Erros**, 9 avisos)
* **Relatório DRC do Layout da PCB:** [`04_esc_lcd_adxl345_buck_buttons-drc.rpt`](./04_esc_lcd_adxl345_buck_buttons-drc.rpt) (**0 Erros Elétricos**, **0 Ilhas Desconectadas**)
* **Pré-visualizações e Desenhos Técnicos:**
  * [Esquemático em PDF](./04_esc_lcd_adxl345_buck_buttons.pdf)
  * [Layout da PCB em PDF Multipágina (F.Cu, B.Cu, Silk, Edge)](./04_esc_lcd_adxl345_buck_buttons_pcb.pdf)
  * [Exportação Central em PDF](../../exports/schematics/04_esc_lcd_adxl345_buck_buttons.pdf)
  * [Exportação em SVG](./04_esc_lcd_adxl345_buck_buttons.svg)
* **Scripts Geradores Automatizados:**
  * Gerador do Esquemático: [`build_04_schematic.py`](./build_04_schematic.py)
  * Gerador do Layout da PCB: [`build_04_pcb.py`](./build_04_pcb.py)
* **Arquivos de Fabricação CNC LPKF (Gerbers & Furadeira):** [`manufacturing/gerber/`](./manufacturing/gerber/)

---

## 🛠️ Especificações de Fabricação da PCB (CNC LPKF & Rebites Manuais)

A placa foi projetada e roteada sob medida para usinagem mecânica em fresadora CNC LPKF com substrato FR4 face dupla (1,6 mm, 1 oz cobre) e aplicação manual de rebites de ilhós para interconexão entre faces:

| Parâmetro | Valor de Projeto | Justificativa / Norma de Fabricação |
| :--- | :--- | :--- |
| **Dimensões do Contorno** | 100,0 mm × 80,0 mm | Padrão Eurocard compacto, camada `Edge.Cuts` |
| **Furos de Fixação (M3)** | 4 furos Ø 3,2 mm | Coordenadas a 4,0 mm das bordas: `(4,4)`, `(96,4)`, `(4,76)`, `(96,76)` |
| **Isolamento Mínimo (*Clearance*)** | **0,4 mm** | Compatível com fresa de isolamento LPKF de 0,2 mm / 0,3 mm em placa sem máscara |
| **Largura de Trilha Potência 12V** | **1,5 mm** | Suporta surtos de corrente da ESC e do conversor Buck LM2596 |
| **Largura de Trilha Lógica (5V / 3V3)** | **0,8 mm** | Distribuição de baixa impedância para ESP32 e sensores |
| **Largura de Trilha Sinais (I2C, ADC, PWM)**| **0,6 mm** | Alta robustez mecânica para fresagem CNC sem delaminação de cobre |
| **Vias para Rebites LPKF** | **Ø Externo 1,6 mm / Furo 0,8 mm** | Anel anular de **0,4 mm** para prensagem com ponteira mecânica de rebite LPKF |
| **Acessibilidade dos Rebites** | **100% Livre** | Nenhuma via posicionada sob o ESP32, LM2596 ou conectores |
| **Plano de Terra (*GND Plane*)** | **Zone B.Cu Integral** | Plano contínuo com alívios térmicos nas ilhas THT para blindagem EMI |

---

## 🔌 Mapeamento de Componentes e Pinos

### 1. J1 - Entrada de Alimentação 12V DC (Jack P4 / Borne)
* **Pino 1 (+12V_IN):** Entrada de tensão bruta da fonte externa de bancada (Net Label `+12V_RAW`).
* **Pino 2 (GND):** Referência principal de terra comum do circuito (com diretiva `PWR_FLAG`).

### 2. SW1 - Chave Geral Liga/Desliga Gangorra KCD1
* **Pino 1:** Conecta à entrada bruta `+12V_RAW`.
* **Pino 2:** Saída de 12V chaveada (Net Label `+12V_SWITCHED`, com diretiva `PWR_FLAG`).
* **Função:** Interrupção física imediata da linha de potência de 12V antes de alimentar o conversor Buck e a ESC.

### 3. C1 - Capacitor Eletrolítico Buffer (470 µF / 25V)
* **Pino 1 (+):** Conectado à linha de 12V chaveada (`+12V_SWITCHED`).
* **Pino 2 (-):** Conectado ao terra comum `GND`.
* **Função:** Amortecimento de transientes e absorção de corrente pulsada de chaveamento dos MOSFETs da ESC.

### 4. VR1 - Módulo Conversor Step-Down Buck DC-DC LM2596 (12V ➔ 5V 3A)
* **Pino 1 (IN+):** Alimentado pela linha chaveada `+12V_SWITCHED`.
* **Pino 2 (IN-):** Referência de terra `GND` (`power_in`).
* **Pino 3 (OUT+):** Fornece tensão regulada de **`+5V`** (`power_out`) para a ESP32 e o Display LCD.
* **Pino 4 (OUT-):** Conectado à referência comum `GND` (`power_in`).

### 5. JOY1 - Módulo Joystick Analógico de 2 Eixos com Botão Integrado
* **Pino 1 (GND):** Barramento comum `GND`.
* **Pino 2 (VCC):** Alimentado em **`+3V3`** para compatibilidade com os canais ADC1 da ESP32 (evita sobretensão).
* **Pino 3 (VRx):** Saída analógica horizontal ➔ `U1:GPIO34` (Net Label `JOY_X`).
* **Pino 4 (VRy):** Saída analógica vertical ➔ `U1:GPIO35` (Net Label `JOY_Y`).
* **Pino 5 (SW):** Saída do pushbutton digital ➔ `U1:GPIO32` (Net Label `JOY_SW`, leitura com `INPUT_PULLUP`).

### 6. U1 - Microcontrolador ESP32 DevKit V1 (30 pinos)
* **Alimentação:**
  * Pino 15 (`VIN`): Recebe `+5V` regulados do conversor LM2596.
  * Pino 30 (`3V3`): Barramento regulado `+3V3` fornecido pelo LDO interno da ESP32 (com `PWR_FLAG`).
  * Pinos 14 e 29 (`GND`): Referência de terra comum.
* **Comunicação I2C e Sinais:**
  * Pino 4 (`GPIO34`): Leitura ADC1 do eixo X do joystick (`JOY_X`).
  * Pino 5 (`GPIO35`): Leitura ADC1 do eixo Y do joystick (`JOY_Y`).
  * Pino 6 (`GPIO32`): Leitura digital do clique do joystick (`JOY_SW`).
  * Pino 20 (`GPIO21`): Linha de dados I2C (`I2C_SDA`).
  * Pino 17 (`GPIO22`): Linha de clock I2C (`I2C_SCL`).
  * Pino 22 (`GPIO18`): Sinal PWM de 50 Hz para a ESC (`PWM_ESC`).
* **Pinos Não Utilizados:** Todos associados a diretivas `No Connect` (X) para aprovação estrita no ERC.

### 7. DS1 - Display LCD 16x2 com Interface I2C (PCF8574)
* **Pino 1 (GND):** Barramento comum `GND`.
* **Pino 2 (VCC):** Alimentado pela linha `+5V` do conversor LM2596 (proporciona alto contraste).
* **Pino 3 (SDA):** Conectado à rede `I2C_SDA` (`GPIO21`).
* **Pino 4 (SCL):** Conectado à rede `I2C_SCL` (`GPIO22`).

### 8. U2 - Módulo Acelerômetro MEMS GY-291 (ADXL345)
* **Pino 1 (VCC) e Pino 3 (CS):** Conectados ao barramento `+3V3` *(CS em nível alto força operação em modo I2C)*.
* **Pino 2 (GND) e Pino 4 (SDO):** Conectados a `GND` *(SDO em nível baixo define endereço físico I2C `0x53`)*.
* **Pino 5 (SDA):** Conectado à rede `I2C_SDA` (`GPIO21`).
* **Pino 6 (SCL):** Conectado à rede `I2C_SCL` (`GPIO22`).
* **Pinos 7 e 8 (INT1 / INT2):** Desconectados (`No Connect`).

### 9. J2 - Chicote de Controle da ESC (3 Vias)
* **Pino 1 (PWM):** Sinal de controle do motor (`PWM_ESC`).
* **Pino 2 (5V BEC):** Desconectado (`No Connect`), com isolamento elétrico preventivo.
* **Pino 3 (GND):** Referência de terra de sinal unificada ao `GND`.

### 10. J3 - Borne de Alimentação de Potência da ESC
* **Pino 1 (+12V_ESC):** Conectado à linha de 12V chaveada (`+12V_SWITCHED`).
* **Pino 2 (GND_ESC):** Conectado à referência de terra comum `GND`.

### 11. J4 - Conector Trifásico para o Motor BLDC 1806
* **Pinos 1, 2 e 3:** Conexão direta às fases U, V, W do motor BLDC (Net Labels `BLDC_PHASE_A`, `BLDC_PHASE_B`, `BLDC_PHASE_C`).

---

## 💡 Instrução para Atualização na Janela do KiCad

Como o KiCad 10 mantém o projeto em memória enquanto aberto:
1. Feche a janela do editor de esquemático selecionando **Descartar / Não Salvar** (caso a janela ainda esteja com a folha em branco na RAM).
2. Dê um duplo clique no arquivo [`04_esc_lcd_adxl345_buck_buttons.kicad_sch`](./04_esc_lcd_adxl345_buck_buttons.kicad_sch) para que o KiCad recarregue o novo esquemático gerado no disco com todas as conexões e símbolos!
