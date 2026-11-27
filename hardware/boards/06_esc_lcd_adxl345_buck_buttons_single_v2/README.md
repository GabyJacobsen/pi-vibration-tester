# Placa da Bancada de Ensaios Vibratórios Autônoma - OBSAT (Face Simples / Single-Layer)

**Versão:** v5.3 (Single-Layer CNC LPKF - 100x85mm, Vão Alargado e Furos M3 Inset 7mm)  
**Projeto KiCad:** `06_esc_lcd_adxl345_buck_buttons_single_v2`  
**Instituição:** IFSC / Equipe Ad Astra - OBSAT  
**Data:** 04/11/2026  

---

## 1. Visão Geral e Justificativa

Esta versão foi desenvolvida sob medida para simplificar e acelerar a **fabricação na fresadora CNC LPKF** do laboratório:
1. **Face Simples (Single-Sided FR4):** Roteamento elétrico 100% contido na camada inferior de cobre (`B.Cu`), onde ocorre a fresagem/isolação e o plano de terra contínuo (`GND`).
2. **Zero Rebites Manuais (Zero Rivets / Eyelets):** Elimina completamente a necessidade de cravar rebites manuais na CNC LPKF para conectar camadas, um processo manual demorado e sujeito a falhas de contato elétrico.
3. **Apenas 1 Único Wire Jumper em Toda a Placa (JMP3):** Eliminou-se também o jumper JMP2 através de roteamento direto no cobre inferior (B.Cu). Resta unicamente o jumper de fio JMP3 com passo standard industrial de 500 mils (12.70 mm), perfeitamente alinhado ao Pino 9 da ESP32, necessário exclusivamente para transpor os 3 sinais do joystick.
4. **Módulo LM2596 e ESP32 38 Pinos com Modelos 3D STEP Reais:** Módulo Step-Down LM2596 ($44	imes 21\text{ mm}$) e ESP32 DevKit 38 pinos integrados em 3D, garantindo verificação visual de folgas mecânicas sem nenhuma sobreposição física.
5. **Orientação dos Bornes para Fora:** Aberturas dos bornes de parafuso voltadas para a borda externa da placa (Norte para J1 e SW1; Leste para J3), garantindo entrada ergonômica e limpa dos condutores de fiação.
6. **Serigrafia de Pinagem Completa (Foolproof Hand Soldering):** Cada terminal, pino de conector, borne e capacitor possui seu rótulo na serigrafia (`+12V`, `GND`, `IN`, `OUT`, `+`, `-`, `IN+`, `IN-`, `OUT+`, `OUT-`, `3V3`, `5V`, `SDA`, `SCL`, `VRX`, `VRY`, `SW`, `PWM`), eliminando erros na montagem manual.

---

## 2. Especificações de Fabricação para CNC LPKF

- **Dimensões da Placa:** $100.0\text{ mm} \times 85.0\text{ mm}$ (Área útil espaçosa e ergonômica).
- **Substrato:** FR4 Face Simples (cobre apenas em `B.Cu`), espessura 1.6 mm.
- **Largura das Trilhas:**
  - Potência (+12V_RAW, +12V_SWITCHED): $1.50\text{ mm}$
  - Alimentação (+5V, +3V3): $0.80\text{ mm}$
  - Sinais (Joystick, I2C, PWM): $0.60\text{ mm}$
  - Cantos: Chanfrados a $45^\circ$ com miters suaves (sem ângulos retos de $90^\circ$).
- **Isolação Mínima de Cobre (Clearance):** $\ge 0.40\text{ mm}$ (compatível com fresa de isolação cônica de 0.2 mm a 0.4 mm).
- **Diâmetros de Brocas de Furação (Drill Tools):**
  - Furos de Fixação M3 (H1 a H4): $3.2\text{ mm}$ (não metalizados em $(7,7), (93,7), (7,78), (93,78)$)
  - Bornes de Potência e Chave (J1, SW1, J3): $1.3\text{ mm}$ (pads $2.5\text{ mm} \times 2.5\text{ mm}$)
  - Módulo LM2596 (VR1): $1.2\text{ mm}$ (pads $2.5\text{ mm} \times 2.5\text{ mm}$, furação real $41.0\times 18.5\text{ mm}$)
  - Capacitor C1, Soquetes ESP32 e Barras de Pinos (U1, DS1, JOY1, U2, J2): $1.0\text{ mm}$ (pads $\varnothing 2.0\text{ mm}$)
  - Ilhas do Wire Jumper JMP3: $0.9\text{ mm}$ (pads $\varnothing 1.8\text{ mm}$)

---

## 3. Tabela de Wire Jumpers (Pontes de Fio)

| Jumper | Rede | Pad 1 (X, Y) [mm] | Pad 2 (X, Y) [mm] | Comprimento | Função | Status |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| **JMP1** | `+5V` | — | — | — | Eliminado: Roteado 100% em B.Cu pelo topo/oeste | **ELIMINADO** |
| **JMP2** | `+3V3` | — | — | — | Eliminado: Roteamento direto 100% planar em B.Cu da ESP32 ao Joystick | **ELIMINADO** |
| **JMP3** | `+3V3` | $(33.76, 67.50)$ | $(46.46, 67.50)$ | $12.70\text{ mm}$ (500 mils) | Pula as 3 linhas do Joystick (alinhado ao Pino 9 da ESP32) | **MANTIDO (ÚNICO)** |
| **JMP4** | `/PWM_ESC` | — | — | — | Eliminado: Sinal movido para GPIO13 (U1:15) descendo reto | **ELIMINADO** |
| **JMP5** | `/I2C_SDA`| — | — | — | Eliminado: Pinos de I2C alinhados no U2 (P5: SCL, P6: SDA) | **ELIMINADO** |

*Nota de montagem:* Apenas 1 jumper de fio é necessário em toda a placa (JMP3). Ele possui espaçamento standard de 500 mils (12.70 mm), facilitando a dobragem e montagem no lado superior (`F.SilkS`).

---

## 4. Pinagem e Conexões Principais

- **ESP32 DevKit V1 (38 Pinos - U1):**
  - Pino 1: `+3V3` (Saída do regulador interno para Joystick e ADXL345)
  - Pino 5: `/JOY_X` (Entrada ADC GPIO34)
  - Pino 6: `/JOY_Y` (Entrada ADC GPIO35)
  - Pino 7: `/JOY_SW` (Entrada Digital GPIO32 com Pull-Up)
  - Pino 14: `GND`
  - Pino 15: `/PWM_ESC` (**GPIO13** - Sinal PWM para ESC com timer LEDC de alta resolução)
  - Pino 19: `+5V` (Entrada VIN alimentada pelos 5.0V do LM2596)
  - Pino 20: `GND`
  - Pino 22: `/I2C_SCL` (GPIO22)
  - Pino 25: `/I2C_SDA` (GPIO21)
  - Pino 26: `GND`
  - Pino 28: `NC` (Anteriormente GPIO18, agora livre)
- **Display LCD 16x2 I2C (DS1):**
  - Pino 1: GND | Pino 2: +5V | Pino 3: SDA | Pino 4: SCL
- **Módulo Joystick 2 Eixos + Botão (JOY1):**
  - Pino 1: GND | Pino 2: +3V3 | Pino 3: VRX | Pino 4: VRY | Pino 5: SW
- **Sensor Acelerômetro ADXL345 GY-291 (U2):**
  - Pino 1: 3V3 | Pino 2: GND | Pino 3: CS (+3V3) | Pino 4: SDO (GND) | Pino 5: SCL | Pino 6: SDA | Pinos 7 e 8: NC
- **Alimentação de Potência e Chave Geral:**
  - J1: Borne Entrada 12V (+12V / GND) - abertura para o Norte
  - SW1: Borne Chave Geral KCD1 (IN / OUT) - abertura para o Norte
  - C1: Capacitor Eletrolítico 470µF 50V (+ / -) - folga mecânica livre de componentes
  - VR1: Módulo Regulador Step-Down LM2596 (IN+ / IN- / OUT+ / OUT-)
  - J3: Borne Potência ESC 12V (+12V / GND) - abertura para o Leste
  - J2: Barra de Pinos Sinal ESC (PWM / NC / GND)
  - *Nota Motor BLDC:* Conecta-se diretamente às saídas de potência do ESC 30A (fora da PCB), mantendo a documentação no esquemático elétrico como referência de sistema.

> [!NOTE]
> **Ajuste no Firmware (PlatformIO / Arduino IDE):**  
> Atualize a definição do pino da ESC para o GPIO13:  
> ```cpp
> #define ESC_PIN 13  // Atualizado da versão anterior (GPIO18 -> GPIO13)
> ```

---

## 5. Resultados de Validação ERC e DRC

- **Regras Elétricas do Esquemático (ERC):**
  - **0 Erros**
- **Regras de Projeto do PCB (DRC KiCad CLI):**
  - **0 Erros de cruzamento (Tracks Crossing: 0)**
  - **0 Curtos-circuitos (Shorting Items: 0)**
  - **0 Violações de isolação (Clearance Violations: 0)**
  - **0 Violações de furação (Hole Clearance: 0)**
  - **0 Violações de máscara de solda (Solder Mask Bridge: 0)**
  - **0 Violações de serigrafia (Silk Overlap / Silk Clipped: 0)**
  - **0 Itens desconectados** (todas as redes com 100% de conectividade).

---

## 6. Arquivos do Projeto

- `06_esc_lcd_adxl345_buck_buttons_single_v2.kicad_pro`: Arquivo de projeto KiCad 10.
- `06_esc_lcd_adxl345_buck_buttons_single_v2.kicad_sch`: Esquemático elétrico KiCad 10.
- `06_esc_lcd_adxl345_buck_buttons_single_v2.kicad_pcb`: Layout de PCB Face Simples com zona contínua de GND preenchida.
- `3d_models/`: Diretório dedicado com os modelos sólidos CAD 3D (`LM2596.step` e `PCB_ESP32-38Pines.step`).
- `06_esc_lcd_adxl345_buck_buttons_single_v2_bcu.pdf`: Desenho técnico da camada de cobre inferior para fresagem LPKF.
- `06_esc_lcd_adxl345_buck_buttons_single_v2_assembly.pdf`: Gabarito de montagem com serigrafia e furações.
- `06_esc_lcd_adxl345_buck_buttons_single_v2_pcb.pdf`: Documento técnico consolidado da placa de circuito impresso.
- `06_esc_lcd_adxl345_buck_buttons_single_v2_sch.pdf`: Desenho técnico do esquemático elétrico atualizado.
- `render_3d_iso.png`: Renderização 3D fotorrealística em perspectiva isométrica.
- `render_3d_top.png`: Renderização 3D da face superior dos componentes.
- `render_3d_bottom.png`: Renderização 3D da face inferior das trilhas usinadas em B.Cu.
- `wiring_diagram.png`: Diagrama visual completo de fiação e ligação de chicotes.
- `build_06_pcb.py`: Script determinístico de automação e geração do layout KiCad com caminhos portáveis `${KIPRJMOD}`.
- `build_06_schematic.py`: Script determinístico de automação do esquemático elétrico.
- `generate_wiring_diagram.py`: Script gerador do diagrama visual de fiação.

---

## 7. Diagrama Visual de Fiação e Conexões Externas

Para facilitar a visualização imediata da integração da placa com os componentes da caixa (SolidWorks e montagem em bancada), foi gerado o diagrama de chicotes ilustrado:
- Imagem de alta resolução: [wiring_diagram.png](wiring_diagram.png)
- Script gerador: [generate_wiring_diagram.py](generate_wiring_diagram.py)
