# Bancada de Ensaios Vibratórios OBSAT - Placa 09 (Opção B)
**Projeto:** `09_esc_lcd_adxl345_buck_buttons_single_v2_30p_s2`  
**Arquitetura:** ESP32 DevKit V1 (30 Pinos) - Duas Colunas / Face Simples (`B.Cu`)  
**Dimensões da Placa:** $78.0 \times 78.0\text{ mm}$ (Área: $6.084\text{ mm}^2$)  
**Redução de Área:** **28,4% menor** que a Placa 07 ($100 \times 85\text{ mm} = 8.500\text{ mm}^2$)  
**Data:** 20/11/2026 | **Revisão:** v3.3-30P-OptB  

---

## 1. Visão Geral e Arquitetura (Opção B)

A **Placa 09 (Opção B)** adota uma topologia quadrada simétrica em **duas colunas verticais paralelas**, segregando fisicamente os domínios de sinal lógico e potência:

1. **Coluna Oeste (Lógica & IHM):** ESP32 DevKit V1 (30P) posicionada na vertical (`rot=180`), com conector USB voltado para a borda Norte.
2. **Coluna Leste (Potência & Regulação):** Entrada 12V (`J1`), Chave Geral (`SW1`), Capacitor de filtro (`C1`), Módulo Buck LM2596 (`VR1`) na vertical (`rot=270`), saída de potência do ESC (`J3`) e sinal PWM do ESC (`J2`) na borda Leste.
3. **Borda Frontal Sul ($Y = 63.00\text{ mm}$):** Conectores frontais de bancada (`JOY1` Joystick, `U2` ADXL345, `DS1` LCD 16x2 I2C).
4. **Fabricação Rápida em CNC LPKF (Face Simples):**
   - **ZERO Jumpers de Fio** (*Zero Wire Bridges*).
   - **ZERO Rebites Condutivos** (*Zero Rivets / VIAs*).
   - Roteamento 100% planar exclusivamente na camada inferior (`B.Cu`).

---

## 2. Remapeamento Estratégico de Pinos (ESP32 30P)

Idêntico ao implementado na Placa 08 (Opção A) para manter compatibilidade total de firmware:
- **I2C_SCL:** **GPIO25** (Pino 8 da ESP32 30P)
- **I2C_SDA:** **GPIO26** (Pino 9 da ESP32 30P)

```cpp
#include <Wire.h>
#define I2C_SDA 26
#define I2C_SCL 25
// Wire.begin(I2C_SDA, I2C_SCL, 400000);
```

---

## 3. Regras de Design e Validação (KiCad 10.0)

- **Larguras de Trilha:** `1.50 mm` (12V), `0.80 mm` (5V / 3V3), `0.60 mm` (Sinais / I2C / PWM).
- **Clearance Geral:** $\ge 0.40\text{ mm}$.
- **ERC (Electrical Rules Check):** **0 Erros**, 9 Avisos de biblioteca KiCad.
- **DRC (Design Rules Check):** **0 Erros**, **0 Itens Desconectados**, **0 Cruzamentos**, **0 Curtos**, 14 Avisos de biblioteca KiCad.

---

## 4. Documentos e Entregáveis Disponíveis

- **Esquemático KiCad:** [09_esc_lcd_adxl345_buck_buttons_single_v2_30p_s2.kicad_sch](file:///C:/Users/gabyj/VS%20Code/pi-vibration-tester/hardware/boards/09_esc_lcd_adxl345_buck_buttons_single_v2_30p_s2/09_esc_lcd_adxl345_buck_buttons_single_v2_30p_s2.kicad_sch)
- **Layout PCB KiCad:** [09_esc_lcd_adxl345_buck_buttons_single_v2_30p_s2.kicad_pcb](file:///C:/Users/gabyj/VS%20Code/pi-vibration-tester/hardware/boards/09_esc_lcd_adxl345_buck_buttons_single_v2_30p_s2/09_esc_lcd_adxl345_buck_buttons_single_v2_30p_s2.kicad_pcb)
- **PDF Técnico do Esquemático:** [09_esc_lcd_adxl345_buck_buttons_single_v2_30p_s2-schematic.pdf](file:///C:/Users/gabyj/VS%20Code/pi-vibration-tester/hardware/boards/09_esc_lcd_adxl345_buck_buttons_single_v2_30p_s2/09_esc_lcd_adxl345_buck_buttons_single_v2_30p_s2-schematic.pdf)
- **PDF Técnico de Montagem (PCB):** [09_esc_lcd_adxl345_buck_buttons_single_v2_30p_s2-pcb.pdf](file:///C:/Users/gabyj/VS%20Code/pi-vibration-tester/hardware/boards/09_esc_lcd_adxl345_buck_buttons_single_v2_30p_s2/09_esc_lcd_adxl345_buck_buttons_single_v2_30p_s2-pcb.pdf)
- **PDF Técnico de Usinagem CNC (B.Cu Espelhado):** [09_esc_lcd_adxl345_buck_buttons_single_v2_30p_s2-bcu.pdf](file:///C:/Users/gabyj/VS%20Code/pi-vibration-tester/hardware/boards/09_esc_lcd_adxl345_buck_buttons_single_v2_30p_s2/09_esc_lcd_adxl345_buck_buttons_single_v2_30p_s2-bcu.pdf)
- **Pasta de Gerbers e Furação LPKF:** [gerber/](file:///C:/Users/gabyj/VS%20Code/pi-vibration-tester/hardware/boards/09_esc_lcd_adxl345_buck_buttons_single_v2_30p_s2/gerber/)
- **Render 3D Isométrico:** [render_3d_iso.png](file:///C:/Users/gabyj/VS%20Code/pi-vibration-tester/hardware/boards/09_esc_lcd_adxl345_buck_buttons_single_v2_30p_s2/render_3d_iso.png)
- **Render 3D Topo:** [render_3d_top.png](file:///C:/Users/gabyj/VS%20Code/pi-vibration-tester/hardware/boards/09_esc_lcd_adxl345_buck_buttons_single_v2_30p_s2/render_3d_top.png)
- **Render 3D Inferior (Cobre B.Cu):** [render_3d_bottom.png](file:///C:/Users/gabyj/VS%20Code/pi-vibration-tester/hardware/boards/09_esc_lcd_adxl345_buck_buttons_single_v2_30p_s2/render_3d_bottom.png)
