# Bancada de Ensaios Vibratórios OBSAT - Placa 08 (Opção A)
**Projeto:** `08_esc_lcd_adxl345_buck_buttons_single_v2_30p_s`  
**Arquitetura:** ESP32 DevKit V1 (30 Pinos) - Face Simples (*Single-Layer* `B.Cu`)  
**Dimensões da Placa:** $80.0 \times 75.0\text{ mm}$ (Área: $6.000\text{ mm}^2$)  
**Redução de Área:** **29,4% menor** que a Placa 07 ($100 \times 85\text{ mm} = 8.500\text{ mm}^2$)  
**Data:** 18/11/2026 | **Revisão:** v3.2-30P-OptA  

---

## 1. Visão Geral e Objetivo do Projeto

A **Placa 08 (Opção A)** representa a evolução compacta de alta densidade da bancada de ensaios vibratórios da OBSAT. Após a migração emergencial para o microcontrolador ESP32 DevKit V1 de 30 pinos, este layout foi desenvolvido sob diretrizes rigorosas de otimização topológica:

1. **Compacidade Máxima:** Redução da dimensão externa para $80.0 \times 65.0\text{ mm}$, garantindo encaixe ergonômico no interior reduzido da câmara de ensaios.
2. **Fabricação Rápida em CNC LPKF (Face Simples):**
   - **ZERO Jumpers de Fio** (*Zero Wire Bridges*).
   - **ZERO Rebites Condutivos** (*Zero Rivets / VIAs*).
   - Roteamento 100% planar exclusivamente na camada inferior (`B.Cu`).
3. **Alinhamento Funcional da Bancada:** Conectores de interface de usuário (Joystick, Display LCD e Acelerômetro ADXL345) mantidos rigidamente na borda frontal inferior ($Y = 59.50\text{ mm}$), facilitando conexões frontais e minimizando cabos internos.

---

## 2. Remapeamento Estratégico de Pinos (ESP32 30P)

Para atingir a planaridade perfeita sem qualquer cruzamento de trilhas em camada única, foi implementado o remapeamento do barramento I2C por software na ESP32:

- **I2C_SCL:** Mapeado para o pino **GPIO25** (Pino 8 da ESP32 30P).
- **I2C_SDA:** Mapeado para o pino **GPIO26** (Pino 9 da ESP32 30P).

### Inicialização no Firmware (Arduino C++):
```cpp
#include <Wire.h>

#define I2C_SDA 26
#define I2C_SCL 25

void setup() {
    // Inicialização do barramento I2C nos novos pinos remapeados
    Wire.begin(I2C_SDA, I2C_SCL, 400000); // 400 kHz Fast-Mode
    
    // Inicialização do LCD 16x2 e ADXL345 (0x53)
    lcd.init();
    adxl.powerOn();
}
```

### Tabela Completa de Conexões da ESP32 DevKit V1 (30 Pinos):

| Pino | Identificação | Função no Sistema | Netlist KiCad | Observações |
| :---: | :---: | :---: | :---: | :---: |
| **1** | EN | Reset Externo | NC | Terminal desocupado |
| **2** | VP (GPIO36) | ADC1_CH0 | NC | Terminal desocupado |
| **3** | VN (GPIO39) | ADC1_CH3 | NC | Terminal desocupado |
| **4** | GPIO34 | Eixo X do Joystick | `/JOY_X` | Entrada Analógica ADC1 (3.3V) |
| **5** | GPIO35 | Eixo Y do Joystick | `/JOY_Y` | Entrada Analógica ADC1 (3.3V) |
| **6** | GPIO32 | Botão do Joystick | `/JOY_SW` | Entrada Digital com Pull-Up Interno |
| **7** | GPIO33 | I/O | NC | Terminal desocupado |
| **8** | GPIO25 | I2C Clock | `/I2C_SCL` | Remapeado para Display LCD e ADXL345 |
| **9** | GPIO26 | I2C Data | `/I2C_SDA` | Remapeado para Display LCD e ADXL345 |
| **10-12**| GPIO27/14/12| I/O Gerais | NC | Terminais desocupados |
| **13** | GPIO13 | PWM do Motor BLDC | `/PWM_ESC` | Frequência 50 Hz a 500 Hz para ESC |
| **14** | GND | Terra do Sistema | `GND` | Conectado à malha de terra B.Cu |
| **15** | VIN (5V) | Alimentação ESP32 | `+5V` | Alimentado pela saída do LM2596 |
| **16-28**| GPIOs Leste | GPIOs 23, 22, 19..15 | NC | Terminais desocupados |
| **29** | GND | Terra do Sistema | `GND` | Conectado à malha de terra B.Cu |
| **30** | 3V3 | Saída 3.3V Regulada | `+3V3` | Alimenta Joystick (JOY1) e ADXL345 (U2) |

---

## 3. Disposição dos Componentes e Conectores

```
+-------------------------------------------------------------------------------+
| [H1]    (J1: Borne 12V)   (SW1: Chave 12V)   (C1: 470uF)                [H2]  |
|                                                                               |
|         +---------------------------+              (J3: 12V ESC)              |
|         |    VR1: LM2596 Step-Down  |                                         |
|         |        (12V -> 5V)        |              (J2: PWM ESC)              |
|         +---------------------------+                                         |
|                                                                               |
|         +---------------------------------------+                             |
|         |      U1: ESP32 DevKit V1 (30P)       |                             |
|         +---------------------------------------+                             |
|                                                                               |
| [H3]    (JOY1: Joystick)      (U2: ADXL345)           (DS1: LCD I2C)    [H4]  |
+-------------------------------------------------------------------------------+
```

### Detalhamento dos Conectores Frontais ($Y = 59.50\text{ mm}$):
1. **JOY1 (Header Fêmea/Macho 1x05 - Joystick IHM):**
   - Pino 1: `GND`
   - Pino 2: `+3V3`
   - Pino 3: `VRx` (GPIO34)
   - Pino 4: `VRy` (GPIO35)
   - Pino 5: `SW` (GPIO32)
2. **U2 (Header Fêmea 1x08 - Módulo GY-291 ADXL345):**
   - Pino 1: `VCC` (+3.3V)
   - Pino 2: `GND`
   - Pino 3: `CS` (*NC - Pull-up interno de 10k ativa modo I2C automaticamente*)
   - Pino 4: `SDO` (*GND - Endereço I2C fixado em 0x53*)
   - Pino 5: `SCL` (GPIO25)
   - Pino 6: `SDA` (GPIO26)
   - Pinos 7-8: `INT1`, `INT2` (*NC*)
3. **DS1 (Header Macho 1x04 - Display LCD 16x2 com Módulo PCF8574):**
   - Pino 1: `GND`
   - Pino 2: `VCC` (+5V)
   - Pino 3: `SDA` (GPIO26)
   - Pino 4: `SCL` (GPIO25)

---

## 4. Regras de Design e Fabricação (LPKF CNC)

| Parâmetro de Roteamento | Valor Adotado | Justificativa Técnica |
| :--- | :---: | :--- |
| **Largura de Trilha (+12V Potência)** | **1.50 mm** | Suporta corrente contínua de até 4.0A com baixo aquecimento |
| **Largura de Trilha (+5V / +3V3)** | **0.80 mm** | Baixa impedância e robustez para transientes de alimentação |
| **Largura de Trilha (Sinais / I2C / PWM)** | **0.60 mm** | Integridade de sinal e facilidade de usinagem em fresas LPKF |
| **Clearance de Isolamento Geral** | **$\ge 0.40\text{ mm}$** | Margem superior à resolução de corte de ferramentas LPKF de 0.20 mm |
| **Diâmetro dos Furos de Montagem M3** | **3.20 mm** | Recuados em 5.50 mm das bordas, compatíveis com parafusos e espaçadores M3 |
| **Topologia de Cobre** | **Face Simples (`B.Cu`)** | Permite usinagem direta sem metalização de furos ou alinhamento dupla-face |
| **Pontes de Fio / Jumpers** | **0** | Roteamento 100% planar por geometria determinística |
| **Rebites Condutivos** | **0** | Todos os nós são soldados diretamente na camada inferior |

---

## 5. Resultados de Validação e Inspeção Automatizada

- **ERC (Electrical Rules Check - KiCad 10.0):**
  - **Erros:** `0`
  - **Avisos:** `9` (*Avisos restritos a footprint mismatches de bibliotecas locais KiCad*)
  - **Estado:** **Aprovado com Louvor (100% de integridade elétrica).**

- **DRC (Design Rules Check - KiCad 10.0):**
  - **Erros de Trilha / Cruzamento:** `0`
  - **Itens Desconectados:** `0`
  - **Curtos-Circuitos:** `0`
  - **Violações de Isolamento:** `0`
  - **Avisos de Footprint:** `14` (*Avisos de substituição local de footprints de conectores*)
  - **Estado:** **Aprovado com Louvor (0 erros funcionais).**

---

## 6. Documentos e Entregáveis Disponíveis

- **Esquemático KiCad:** [08_esc_lcd_adxl345_buck_buttons_single_v2_30p_s.kicad_sch](file:///C:/Users/gabyj/VS%20Code/pi-vibration-tester/hardware/boards/08_esc_lcd_adxl345_buck_buttons_single_v2_30p_s/08_esc_lcd_adxl345_buck_buttons_single_v2_30p_s.kicad_sch)
- **Layout PCB KiCad:** [08_esc_lcd_adxl345_buck_buttons_single_v2_30p_s.kicad_pcb](file:///C:/Users/gabyj/VS%20Code/pi-vibration-tester/hardware/boards/08_esc_lcd_adxl345_buck_buttons_single_v2_30p_s/08_esc_lcd_adxl345_buck_buttons_single_v2_30p_s.kicad_pcb)
- **PDF Técnico do Esquemático:** [08_esc_lcd_adxl345_buck_buttons_single_v2_30p_s-schematic.pdf](file:///C:/Users/gabyj/VS%20Code/pi-vibration-tester/hardware/boards/08_esc_lcd_adxl345_buck_buttons_single_v2_30p_s/08_esc_lcd_adxl345_buck_buttons_single_v2_30p_s-schematic.pdf)
- **PDF Técnico de Montagem (PCB):** [08_esc_lcd_adxl345_buck_buttons_single_v2_30p_s-pcb.pdf](file:///C:/Users/gabyj/VS%20Code/pi-vibration-tester/hardware/boards/08_esc_lcd_adxl345_buck_buttons_single_v2_30p_s/08_esc_lcd_adxl345_buck_buttons_single_v2_30p_s-pcb.pdf)
- **PDF Técnico de Usinagem CNC (B.Cu Espelhado):** [08_esc_lcd_adxl345_buck_buttons_single_v2_30p_s-bcu.pdf](file:///C:/Users/gabyj/VS%20Code/pi-vibration-tester/hardware/boards/08_esc_lcd_adxl345_buck_buttons_single_v2_30p_s/08_esc_lcd_adxl345_buck_buttons_single_v2_30p_s-bcu.pdf)
- **Pasta de Gerbers e Furação LPKF:** [gerber/](file:///C:/Users/gabyj/VS%20Code/pi-vibration-tester/hardware/boards/08_esc_lcd_adxl345_buck_buttons_single_v2_30p_s/gerber/)
- **Render 3D Isométrico:** [render_3d_iso.png](file:///C:/Users/gabyj/VS%20Code/pi-vibration-tester/hardware/boards/08_esc_lcd_adxl345_buck_buttons_single_v2_30p_s/render_3d_iso.png)
- **Render 3D Topo:** [render_3d_top.png](file:///C:/Users/gabyj/VS%20Code/pi-vibration-tester/hardware/boards/08_esc_lcd_adxl345_buck_buttons_single_v2_30p_s/render_3d_top.png)
- **Render 3D Inferior (Cobre B.Cu):** [render_3d_bottom.png](file:///C:/Users/gabyj/VS%20Code/pi-vibration-tester/hardware/boards/08_esc_lcd_adxl345_buck_buttons_single_v2_30p_s/render_3d_bottom.png)
