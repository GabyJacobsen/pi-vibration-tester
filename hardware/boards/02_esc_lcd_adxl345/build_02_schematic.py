"""
Script de geração determinística do esquemático KiCad 10 para o projeto:
hardware/boards/02_esc_lcd_adxl345/02_esc_lcd_adxl345.kicad_sch

Componentes:
- U1: ESP32 DevKit V1 (30 pinos)
- U2: Módulo Acelerômetro GY-291 (ADXL345)
- DS1: Display LCD 16x2 I2C (PCF8574 - 4 pinos)
- J1: Entrada Jack P4 / Borne 12V
- C1: Capacitor Eletrolítico 470uF / 25V
- J3: Alimentação de Potência ESC
- J2: Conector de Controle do ESC (Chicote 3 vias)
- J4: Conector Trifásico Motor BLDC 1806
"""

import os
import sys
import uuid
import subprocess

PROJECT_DIR = os.path.dirname(os.path.abspath(__file__))
SCH_PATH = os.path.join(PROJECT_DIR, "02_esc_lcd_adxl345.kicad_sch")
NET_PATH = os.path.join(PROJECT_DIR, "02_esc_lcd_adxl345.net")
ERC_PATH = os.path.join(PROJECT_DIR, "02_esc_lcd_adxl345-erc.rpt")
PDF_PATH = os.path.join(PROJECT_DIR, "02_esc_lcd_adxl345.pdf")
SVG_DIR = os.path.join(PROJECT_DIR, "02_esc_lcd_adxl345.svg")
EXPORTS_DIR = os.path.abspath(os.path.join(PROJECT_DIR, "..", "..", "exports"))

KICAD_CLI = r"C:\Program Files\KiCad\10.0\bin\kicad-cli.exe"
SYM_DIR = r"C:\Program Files\KiCad\10.0\share\kicad\symbols"
SHEET_UUID = "9921bb0d-7eeb-4862-9930-d563599b76d3"
PROJECT_NAME = "02_esc_lcd_adxl345"

def uid():
    return str(uuid.uuid4())

def extract_lib_symbol(sym_name: str, lib_filename: str, lib_prefix: str) -> str:
    filepath = os.path.join(SYM_DIR, lib_filename)
    with open(filepath, 'r', encoding='utf-8') as f:
        content = f.read()
    target = f'(symbol "{sym_name}"'
    start = content.find(target)
    if start == -1:
        raise ValueError(f"Símbolo {sym_name} não encontrado em {lib_filename}")
    count = 0
    end = start
    for i in range(start, len(content)):
        if content[i] == '(':
            count += 1
        elif content[i] == ')':
            count -= 1
            if count == 0:
                end = i + 1
                break
    sym_def = content[start:end]
    sym_def = sym_def.replace(f'(symbol "{sym_name}"', f'(symbol "{lib_prefix}:{sym_name}"', 1)
    return sym_def

def get_lib_symbols():
    # Extrai os símbolos oficiais do KiCad 10 para 0 erros e 0 lib_symbol_mismatch
    pwr_3v3 = extract_lib_symbol("+3V3", "power.kicad_sym", "power")
    pwr_5v = extract_lib_symbol("+5V", "power.kicad_sym", "power")
    pwr_12v = extract_lib_symbol("+12V", "power.kicad_sym", "power")
    pwr_gnd = extract_lib_symbol("GND", "power.kicad_sym", "power")
    pwr_flg = extract_lib_symbol("PWR_FLAG", "power.kicad_sym", "power")
    c_pol = extract_lib_symbol("C_Polarized", "Device.kicad_sym", "Device")
    conn_02 = extract_lib_symbol("Conn_01x02", "Connector_Generic.kicad_sym", "Connector_Generic")
    conn_03 = extract_lib_symbol("Conn_01x03", "Connector_Generic.kicad_sym", "Connector_Generic")

    esp32_devkit = """\t(symbol "ESP32_DevKit_V1_30P"
\t\t(pin_names (offset 1.016))
\t\t(exclude_from_sim no)
\t\t(in_bom yes)
\t\t(on_board yes)
\t\t(property "Reference" "U" (at 0 22.86 0) (effects (font (size 1.27 1.27))))
\t\t(property "Value" "ESP32 DevKit V1 (30P)" (at 0 -22.86 0) (effects (font (size 1.27 1.27))))
\t\t(property "Footprint" "Module:DOIT_ESP32_DEVKIT_V1_30PIN" (at 0 0 0) (hide yes) (effects (font (size 1.27 1.27))))
\t\t(property "Description" "DOIT ESP32 DevKit V1 (30-pin DIP layout)" (at 0 0 0) (hide yes) (effects (font (size 1.27 1.27))))
\t\t(symbol "ESP32_DevKit_V1_30P_0_1"
\t\t\t(rectangle (start -12.70 20.32) (end 12.70 -20.32) (stroke (width 0.254) (type default)) (fill (type background)))
\t\t)
\t\t(symbol "ESP32_DevKit_V1_30P_1_1"
\t\t\t(pin input line (at -15.24 17.78 0) (length 2.54) (name "EN" (effects (font (size 1.27 1.27)))) (number "1" (effects (font (size 1.27 1.27)))))
\t\t\t(pin input line (at -15.24 15.24 0) (length 2.54) (name "VP/GPIO36" (effects (font (size 1.27 1.27)))) (number "2" (effects (font (size 1.27 1.27)))))
\t\t\t(pin input line (at -15.24 12.70 0) (length 2.54) (name "VN/GPIO39" (effects (font (size 1.27 1.27)))) (number "3" (effects (font (size 1.27 1.27)))))
\t\t\t(pin input line (at -15.24 10.16 0) (length 2.54) (name "GPIO34" (effects (font (size 1.27 1.27)))) (number "4" (effects (font (size 1.27 1.27)))))
\t\t\t(pin input line (at -15.24 7.62 0) (length 2.54) (name "GPIO35" (effects (font (size 1.27 1.27)))) (number "5" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at -15.24 5.08 0) (length 2.54) (name "GPIO32" (effects (font (size 1.27 1.27)))) (number "6" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at -15.24 2.54 0) (length 2.54) (name "GPIO33" (effects (font (size 1.27 1.27)))) (number "7" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at -15.24 0.00 0) (length 2.54) (name "GPIO25" (effects (font (size 1.27 1.27)))) (number "8" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at -15.24 -2.54 0) (length 2.54) (name "GPIO26" (effects (font (size 1.27 1.27)))) (number "9" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at -15.24 -5.08 0) (length 2.54) (name "GPIO27" (effects (font (size 1.27 1.27)))) (number "10" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at -15.24 -7.62 0) (length 2.54) (name "GPIO14" (effects (font (size 1.27 1.27)))) (number "11" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at -15.24 -10.16 0) (length 2.54) (name "GPIO12" (effects (font (size 1.27 1.27)))) (number "12" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at -15.24 -12.70 0) (length 2.54) (name "GPIO13" (effects (font (size 1.27 1.27)))) (number "13" (effects (font (size 1.27 1.27)))))
\t\t\t(pin power_in line (at -15.24 -15.24 0) (length 2.54) (name "GND" (effects (font (size 1.27 1.27)))) (number "14" (effects (font (size 1.27 1.27)))))
\t\t\t(pin power_in line (at -15.24 -17.78 0) (length 2.54) (name "VIN" (effects (font (size 1.27 1.27)))) (number "15" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at 15.24 17.78 180) (length 2.54) (name "GPIO23" (effects (font (size 1.27 1.27)))) (number "16" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at 15.24 15.24 180) (length 2.54) (name "GPIO22" (effects (font (size 1.27 1.27)))) (number "17" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at 15.24 12.70 180) (length 2.54) (name "TX0/GPIO1" (effects (font (size 1.27 1.27)))) (number "18" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at 15.24 10.16 180) (length 2.54) (name "RX0/GPIO3" (effects (font (size 1.27 1.27)))) (number "19" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at 15.24 7.62 180) (length 2.54) (name "GPIO21" (effects (font (size 1.27 1.27)))) (number "20" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at 15.24 5.08 180) (length 2.54) (name "GPIO19" (effects (font (size 1.27 1.27)))) (number "21" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at 15.24 2.54 180) (length 2.54) (name "GPIO18" (effects (font (size 1.27 1.27)))) (number "22" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at 15.24 0.00 180) (length 2.54) (name "GPIO5" (effects (font (size 1.27 1.27)))) (number "23" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at 15.24 -2.54 180) (length 2.54) (name "TX2/GPIO17" (effects (font (size 1.27 1.27)))) (number "24" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at 15.24 -5.08 180) (length 2.54) (name "RX2/GPIO16" (effects (font (size 1.27 1.27)))) (number "25" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at 15.24 -7.62 180) (length 2.54) (name "GPIO4" (effects (font (size 1.27 1.27)))) (number "26" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at 15.24 -10.16 180) (length 2.54) (name "GPIO2" (effects (font (size 1.27 1.27)))) (number "27" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at 15.24 -12.70 180) (length 2.54) (name "GPIO15" (effects (font (size 1.27 1.27)))) (number "28" (effects (font (size 1.27 1.27)))))
\t\t\t(pin power_in line (at 15.24 -15.24 180) (length 2.54) (name "GND" (effects (font (size 1.27 1.27)))) (number "29" (effects (font (size 1.27 1.27)))))
\t\t\t(pin power_in line (at 15.24 -17.78 180) (length 2.54) (name "3V3" (effects (font (size 1.27 1.27)))) (number "30" (effects (font (size 1.27 1.27)))))
\t\t)
\t)"""

    adxl345 = """\t(symbol "Sensor_Motion:ADXL345"
\t\t(pin_names (offset 1.016))
\t\t(exclude_from_sim no)
\t\t(in_bom yes)
\t\t(on_board yes)
\t\t(property "Reference" "U" (at 0 11.43 0) (effects (font (size 1.27 1.27))))
\t\t(property "Value" "Módulo GY-291 (ADXL345)" (at 0 -11.43 0) (effects (font (size 1.27 1.27))))
\t\t(property "Footprint" "Connector_PinHeader_2.54mm:PinHeader_1x08_P2.54mm_Vertical" (at 0 0 0) (hide yes) (effects (font (size 1.27 1.27))))
\t\t(property "Description" "Módulo Acelerômetro 3 Eixos I2C/SPI" (at 0 0 0) (hide yes) (effects (font (size 1.27 1.27))))
\t\t(symbol "ADXL345_0_1"
\t\t\t(rectangle (start -10.16 10.16) (end 10.16 -10.16) (stroke (width 0.254) (type default)) (fill (type background)))
\t\t)
\t\t(symbol "ADXL345_1_1"
\t\t\t(pin power_in line (at -12.7 7.62 0) (length 2.54) (name "VCC" (effects (font (size 1.27 1.27)))) (number "1" (effects (font (size 1.27 1.27)))))
\t\t\t(pin power_in line (at -12.7 2.54 0) (length 2.54) (name "GND" (effects (font (size 1.27 1.27)))) (number "2" (effects (font (size 1.27 1.27)))))
\t\t\t(pin input line (at -12.7 -2.54 0) (length 2.54) (name "CS" (effects (font (size 1.27 1.27)))) (number "3" (effects (font (size 1.27 1.27)))))
\t\t\t(pin input line (at -12.7 -7.62 0) (length 2.54) (name "SDO" (effects (font (size 1.27 1.27)))) (number "4" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at 12.7 7.62 180) (length 2.54) (name "SDA" (effects (font (size 1.27 1.27)))) (number "5" (effects (font (size 1.27 1.27)))))
\t\t\t(pin input line (at 12.7 2.54 180) (length 2.54) (name "SCL" (effects (font (size 1.27 1.27)))) (number "6" (effects (font (size 1.27 1.27)))))
\t\t\t(pin output line (at 12.7 -2.54 180) (length 2.54) (name "INT1" (effects (font (size 1.27 1.27)))) (number "7" (effects (font (size 1.27 1.27)))))
\t\t\t(pin output line (at 12.7 -7.62 180) (length 2.54) (name "INT2" (effects (font (size 1.27 1.27)))) (number "8" (effects (font (size 1.27 1.27)))))
\t\t)
\t)"""

    lcd = """\t(symbol "Display:LCD_16x2_I2C"
\t\t(pin_names (offset 1.016))
\t\t(exclude_from_sim no)
\t\t(in_bom yes)
\t\t(on_board yes)
\t\t(property "Reference" "DS" (at 0 7.62 0) (effects (font (size 1.27 1.27))))
\t\t(property "Value" "Display LCD 16x2 I2C" (at 0 -7.62 0) (effects (font (size 1.27 1.27))))
\t\t(property "Footprint" "Connector_PinHeader_2.54mm:PinHeader_1x04_P2.54mm_Vertical" (at 0 0 0) (hide yes) (effects (font (size 1.27 1.27))))
\t\t(property "Description" "Display LCD 16x2 com Mochila I2C PCF8574" (at 0 0 0) (hide yes) (effects (font (size 1.27 1.27))))
\t\t(symbol "LCD_16x2_I2C_0_1"
\t\t\t(rectangle (start -10.16 6.35) (end 10.16 -6.35) (stroke (width 0.254) (type default)) (fill (type background)))
\t\t)
\t\t(symbol "LCD_16x2_I2C_1_1"
\t\t\t(pin power_in line (at -12.70 3.81 0) (length 2.54) (name "GND" (effects (font (size 1.27 1.27)))) (number "1" (effects (font (size 1.27 1.27)))))
\t\t\t(pin power_in line (at -12.70 1.27 0) (length 2.54) (name "VCC" (effects (font (size 1.27 1.27)))) (number "2" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at -12.70 -1.27 0) (length 2.54) (name "SDA" (effects (font (size 1.27 1.27)))) (number "3" (effects (font (size 1.27 1.27)))))
\t\t\t(pin input line (at -12.70 -3.81 0) (length 2.54) (name "SCL" (effects (font (size 1.27 1.27)))) (number "4" (effects (font (size 1.27 1.27)))))
\t\t)
\t)"""

    return f"{esp32_devkit}\n{adxl345}\n{lcd}\n{conn_02}\n{conn_03}\n{c_pol}\n{pwr_3v3}\n{pwr_5v}\n{pwr_12v}\n{pwr_gnd}\n{pwr_flg}"

def build_schematic_file():
    print(f"Gerando esquemático: {SCH_PATH}")
    
    texts = [
        '\t(text "Bancada de Ensaio Vibratório (0-233 Hz) - ESP32 + ADXL345 + LCD 16x2 + ESC BLDC"\n\t\t(at 25.40 22.86 0)\n\t\t(effects (font (size 2.54 2.54) (bold yes)) (justify left bottom))\n\t\t(uuid "' + uid() + '")\n\t)',
        '\t(text "1. MICROCONTROLADOR (ESP32 DevKit V1 30-PIN)"\n\t\t(at 35.56 38.10 0)\n\t\t(effects (font (size 1.52 1.52) (bold yes)) (justify left bottom))\n\t\t(uuid "' + uid() + '")\n\t)',
        '\t(text "2. BARRAMENTO I2C: ACELERÔMETRO ADXL345 & DISPLAY LCD 16x2"\n\t\t(at 152.40 38.10 0)\n\t\t(effects (font (size 1.52 1.52) (bold yes)) (justify left bottom))\n\t\t(uuid "' + uid() + '")\n\t)',
        '\t(text "3. ENTRADA 12V, FILTRAGEM, CONTROLE ESC E MOTOR BLDC"\n\t\t(at 152.40 109.22 0)\n\t\t(effects (font (size 1.52 1.52) (bold yes)) (justify left bottom))\n\t\t(uuid "' + uid() + '")\n\t)'
    ]

    wires = []
    labels = []
    ncs = []
    symbols = []

    def wire(x1, y1, x2, y2):
        wires.append(f'\t(wire (pts (xy {x1:.2f} {y1:.2f}) (xy {x2:.2f} {y2:.2f})) (stroke (width 0) (type default)) (uuid "{uid()}"))')

    def label(name, x, y, rot=0, justify="left bottom"):
        labels.append(f'\t(label "{name}" (at {x:.2f} {y:.2f} {rot}) (fields_autoplaced yes) (effects (font (size 1.27 1.27)) (justify {justify})) (uuid "{uid()}"))')

    def nc(x, y):
        ncs.append(f'\t(no_connect (at {x:.2f} {y:.2f}) (uuid "{uid()}"))')

    def pwr_sym(lib_id, val, x, y, rot=0):
        ref_y = y - 2.54 if rot == 0 else y + 2.54
        val_y = y + 1.27 if val == "GND" else y - 1.27
        symbols.append(f"""\t(symbol
\t\t(lib_id "{lib_id}")
\t\t(at {x:.2f} {y:.2f} {rot})
\t\t(unit 1)
\t\t(exclude_from_sim no)
\t\t(in_bom yes)
\t\t(on_board yes)
\t\t(uuid "{uid()}")
\t\t(property "Reference" "#PWR" (at {x:.2f} {ref_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(property "Value" "{val}" (at {x:.2f} {val_y:.2f} 0) (effects (font (size 1.27 1.27))))
\t\t(property "Footprint" "" (at {x:.2f} {y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(pin "1" (uuid "{uid()}"))
\t\t(instances (project "{PROJECT_NAME}" (path "/{SHEET_UUID}" (reference "#PWR") (unit 1))))
\t)""")

    def pwr_flg(x, y):
        symbols.append(f"""\t(symbol
\t\t(lib_id "power:PWR_FLAG")
\t\t(at {x:.2f} {y:.2f} 0)
\t\t(unit 1)
\t\t(exclude_from_sim no)
\t\t(in_bom yes)
\t\t(on_board yes)
\t\t(uuid "{uid()}")
\t\t(property "Reference" "#FLG" (at {x:.2f} {y-1.90:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(property "Value" "PWR_FLAG" (at {x:.2f} {y-3.81:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(property "Footprint" "" (at {x:.2f} {y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(pin "1" (uuid "{uid()}"))
\t\t(instances (project "{PROJECT_NAME}" (path "/{SHEET_UUID}" (reference "#FLG") (unit 1))))
\t)""")

    # 1. U1 - ESP32 DevKit V1 (30 pinos)
    u1_x, u1_y = 88.90, 88.90
    symbols.append(f"""\t(symbol
\t\t(lib_id "ESP32_DevKit_V1_30P")
\t\t(at {u1_x:.2f} {u1_y:.2f} 0)
\t\t(unit 1)
\t\t(exclude_from_sim no)
\t\t(in_bom yes)
\t\t(on_board yes)
\t\t(uuid "{uid()}")
\t\t(property "Reference" "U1" (at {u1_x-10.16:.2f} {u1_y-22.86:.2f} 0) (effects (font (size 1.27 1.27)) (justify left)))
\t\t(property "Value" "ESP32 DevKit V1 (30P)" (at {u1_x-10.16:.2f} {u1_y+22.86:.2f} 0) (effects (font (size 1.27 1.27)) (justify left)))
\t\t(property "Footprint" "Module:DOIT_ESP32_DEVKIT_V1_30PIN" (at {u1_x:.2f} {u1_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
""" + "".join([f'\t\t(pin "{i}" (uuid "{uid()}"))\n' for i in range(1, 31)]) + f"""\t\t(instances (project "{PROJECT_NAME}" (path "/{SHEET_UUID}" (reference "U1") (unit 1))))
\t)""")

    for i in range(1, 14):
        py = u1_y - (20.32 - i * 2.54)
        nc(73.66, py)

    # Pin 14: GND
    wire(73.66, 104.14, 66.04, 104.14)
    pwr_sym("power:GND", "GND", 66.04, 104.14)

    # Pin 15: VIN -> power:+5V com PWR_FLAG
    wire(73.66, 106.68, 63.50, 106.68)
    pwr_sym("power:+5V", "+5V", 63.50, 106.68)
    wire(63.50, 106.68, 63.50, 114.30)
    pwr_flg(63.50, 114.30)

    # Pinos direitos de U1
    nc(104.14, 71.12) # Pin 16: GPIO23

    # Pin 17: GPIO22 (SCL)
    wire(104.14, 73.66, 114.30, 73.66)
    label("I2C_SCL", 114.30, 73.66)

    nc(104.14, 76.20) # Pin 18: TX0
    nc(104.14, 78.74) # Pin 19: RX0

    # Pin 20: GPIO21 (SDA)
    wire(104.14, 81.28, 114.30, 81.28)
    label("I2C_SDA", 114.30, 81.28)

    nc(104.14, 83.82) # Pin 21: GPIO19

    # Pin 22: GPIO18 (PWM)
    wire(104.14, 86.36, 114.30, 86.36)
    label("PWM_ESC", 114.30, 86.36)

    for py in [88.90, 91.44, 93.98, 96.52, 99.06, 101.60]:
        nc(104.14, py)

    # Pin 29: GND
    wire(104.14, 104.14, 114.30, 104.14)
    pwr_sym("power:GND", "GND", 114.30, 104.14)

    # Pin 30: 3V3
    wire(104.14, 106.68, 114.30, 106.68)
    pwr_sym("power:+3V3", "+3V3", 114.30, 106.68)
    wire(114.30, 106.68, 114.30, 114.30)
    pwr_flg(114.30, 114.30)

    # 2. U2 - Módulo ADXL345 (GY-291)
    u2_x, u2_y = 182.88, 66.04
    symbols.append(f"""\t(symbol
\t\t(lib_id "Sensor_Motion:ADXL345")
\t\t(at {u2_x:.2f} {u2_y:.2f} 0)
\t\t(unit 1)
\t\t(exclude_from_sim no)
\t\t(in_bom yes)
\t\t(on_board yes)
\t\t(uuid "{uid()}")
\t\t(property "Reference" "U2" (at {u2_x-7.62:.2f} {u2_y-11.43:.2f} 0) (effects (font (size 1.27 1.27)) (justify left)))
\t\t(property "Value" "Módulo GY-291 (ADXL345)" (at {u2_x-7.62:.2f} {u2_y+11.43:.2f} 0) (effects (font (size 1.27 1.27)) (justify left)))
\t\t(property "Footprint" "Connector_PinHeader_2.54mm:PinHeader_1x08_P2.54mm_Vertical" (at {u2_x:.2f} {u2_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
""" + "".join([f'\t\t(pin "{i}" (uuid "{uid()}"))\n' for i in range(1, 9)]) + f"""\t\t(instances (project "{PROJECT_NAME}" (path "/{SHEET_UUID}" (reference "U2") (unit 1))))
\t)""")

    # Pin 1: VCC
    wire(170.18, 58.42, 162.56, 58.42)
    pwr_sym("power:+3V3", "+3V3", 162.56, 58.42)

    # Pin 2: GND
    wire(170.18, 63.50, 162.56, 63.50)
    pwr_sym("power:GND", "GND", 162.56, 63.50)

    # Pin 3: CS -> 3V3
    wire(170.18, 68.58, 162.56, 68.58)
    pwr_sym("power:+3V3", "+3V3", 162.56, 68.58)

    # Pin 4: SDO -> GND
    wire(170.18, 73.66, 162.56, 73.66)
    pwr_sym("power:GND", "GND", 162.56, 73.66)

    # Pin 5: SDA
    wire(195.58, 58.42, 203.20, 58.42)
    label("I2C_SDA", 203.20, 58.42)

    # Pin 6: SCL
    wire(195.58, 63.50, 203.20, 63.50)
    label("I2C_SCL", 203.20, 63.50)

    # Pin 7: INT1 -> NC
    nc(195.58, 68.58)
    # Pin 8: INT2 -> NC
    nc(195.58, 73.66)

    # 3. DS1 - Display LCD 16x2 I2C (PCF8574)
    ds1_x, ds1_y = 241.30, 66.04
    symbols.append(f"""\t(symbol
\t\t(lib_id "Display:LCD_16x2_I2C")
\t\t(at {ds1_x:.2f} {ds1_y:.2f} 0)
\t\t(unit 1)
\t\t(exclude_from_sim no)
\t\t(in_bom yes)
\t\t(on_board yes)
\t\t(uuid "{uid()}")
\t\t(property "Reference" "DS1" (at {ds1_x-7.62:.2f} {ds1_y-8.89:.2f} 0) (effects (font (size 1.27 1.27)) (justify left)))
\t\t(property "Value" "Display LCD 16x2 I2C" (at {ds1_x-7.62:.2f} {ds1_y+8.89:.2f} 0) (effects (font (size 1.27 1.27)) (justify left)))
\t\t(property "Footprint" "Connector_PinHeader_2.54mm:PinHeader_1x04_P2.54mm_Vertical" (at {ds1_x:.2f} {ds1_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
""" + "".join([f'\t\t(pin "{i}" (uuid "{uid()}"))\n' for i in range(1, 5)]) + f"""\t\t(instances (project "{PROJECT_NAME}" (path "/{SHEET_UUID}" (reference "DS1") (unit 1))))
\t)""")

    # Pin 1: GND
    wire(228.60, 62.23, 220.98, 62.23)
    pwr_sym("power:GND", "GND", 220.98, 62.23)

    # Pin 2: VCC -> +5V
    wire(228.60, 64.77, 220.98, 64.77)
    pwr_sym("power:+5V", "+5V", 220.98, 64.77)

    # Pin 3: SDA
    wire(228.60, 67.31, 220.98, 67.31)
    label("I2C_SDA", 220.98, 67.31, rot=180, justify="right bottom")

    # Pin 4: SCL
    wire(228.60, 69.85, 220.98, 69.85)
    label("I2C_SCL", 220.98, 69.85, rot=180, justify="right bottom")

    # 4. J1 - Entrada 12V DC
    j1_x, j1_y = 165.10, 127.00
    symbols.append(f"""\t(symbol
\t\t(lib_id "Connector_Generic:Conn_01x02")
\t\t(at {j1_x:.2f} {j1_y:.2f} 0)
\t\t(unit 1)
\t\t(exclude_from_sim no)
\t\t(in_bom yes)
\t\t(on_board yes)
\t\t(uuid "{uid()}")
\t\t(property "Reference" "J1" (at {j1_x:.2f} {j1_y-3.81:.2f} 0) (effects (font (size 1.27 1.27))))
\t\t(property "Value" "Jack P4 / Borne 12V" (at {j1_x:.2f} {j1_y+6.35:.2f} 0) (effects (font (size 1.27 1.27))))
\t\t(property "Footprint" "TerminalBlock_Phoenix:TerminalBlock_Phoenix_MKDS-1,5-2-5.08_1x02_P5.08mm_Horizontal" (at {j1_x:.2f} {j1_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(pin "1" (uuid "{uid()}"))
\t\t(pin "2" (uuid "{uid()}"))
\t\t(instances (project "{PROJECT_NAME}" (path "/{SHEET_UUID}" (reference "J1") (unit 1))))
\t)""")

    # Pin 1 (+12V)
    wire(160.02, 127.00, 152.40, 127.00)
    pwr_sym("power:+12V", "+12V", 152.40, 127.00)
    wire(152.40, 127.00, 152.40, 121.92)
    pwr_flg(152.40, 121.92)

    # Pin 2 (GND)
    wire(160.02, 129.54, 152.40, 129.54)
    pwr_sym("power:GND", "GND", 152.40, 129.54)
    wire(152.40, 129.54, 152.40, 134.62)
    pwr_flg(152.40, 134.62)

    # 5. C1 - Capacitor 470uF / 25V
    c1_x, c1_y = 185.42, 127.00
    symbols.append(f"""\t(symbol
\t\t(lib_id "Device:C_Polarized")
\t\t(at {c1_x:.2f} {c1_y:.2f} 0)
\t\t(unit 1)
\t\t(exclude_from_sim no)
\t\t(in_bom yes)
\t\t(on_board yes)
\t\t(uuid "{uid()}")
\t\t(property "Reference" "C1" (at {c1_x+2.54:.2f} {c1_y-1.27:.2f} 0) (effects (font (size 1.27 1.27)) (justify left)))
\t\t(property "Value" "470uF / 25V" (at {c1_x+2.54:.2f} {c1_y+1.27:.2f} 0) (effects (font (size 1.27 1.27)) (justify left)))
\t\t(property "Footprint" "Capacitor_THT:CP_Radial_D10.0mm_P5.00mm" (at {c1_x:.2f} {c1_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(pin "1" (uuid "{uid()}"))
\t\t(pin "2" (uuid "{uid()}"))
\t\t(instances (project "{PROJECT_NAME}" (path "/{SHEET_UUID}" (reference "C1") (unit 1))))
\t)""")

    # Pin 1 (+)
    wire(185.42, 123.19, 185.42, 121.92)
    pwr_sym("power:+12V", "+12V", 185.42, 121.92)

    # Pin 2 (-)
    wire(185.42, 130.81, 185.42, 132.08)
    pwr_sym("power:GND", "GND", 185.42, 132.08)

    # 6. J3 - Saída Potência ESC
    j3_x, j3_y = 215.90, 127.00
    symbols.append(f"""\t(symbol
\t\t(lib_id "Connector_Generic:Conn_01x02")
\t\t(at {j3_x:.2f} {j3_y:.2f} 0)
\t\t(unit 1)
\t\t(exclude_from_sim no)
\t\t(in_bom yes)
\t\t(on_board yes)
\t\t(uuid "{uid()}")
\t\t(property "Reference" "J3" (at {j3_x:.2f} {j3_y-3.81:.2f} 0) (effects (font (size 1.27 1.27))))
\t\t(property "Value" "Alimentação Potência ESC" (at {j3_x:.2f} {j3_y+6.35:.2f} 0) (effects (font (size 1.27 1.27))))
\t\t(property "Footprint" "TerminalBlock_Phoenix:TerminalBlock_Phoenix_MKDS-1,5-2-5.08_1x02_P5.08mm_Horizontal" (at {j3_x:.2f} {j3_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(pin "1" (uuid "{uid()}"))
\t\t(pin "2" (uuid "{uid()}"))
\t\t(instances (project "{PROJECT_NAME}" (path "/{SHEET_UUID}" (reference "J3") (unit 1))))
\t)""")

    # Pin 1 (+12V_ESC)
    wire(210.82, 127.00, 203.20, 127.00)
    pwr_sym("power:+12V", "+12V", 203.20, 127.00)

    # Pin 2 (GND_ESC)
    wire(210.82, 129.54, 203.20, 129.54)
    pwr_sym("power:GND", "GND", 203.20, 129.54)

    # 7. J2 - Chicote Sinal ESC (3 pinos)
    j2_x, j2_y = 177.80, 167.64
    symbols.append(f"""\t(symbol
\t\t(lib_id "Connector_Generic:Conn_01x03")
\t\t(at {j2_x:.2f} {j2_y:.2f} 0)
\t\t(unit 1)
\t\t(exclude_from_sim no)
\t\t(in_bom yes)
\t\t(on_board yes)
\t\t(uuid "{uid()}")
\t\t(property "Reference" "J2" (at {j2_x:.2f} {j2_y-5.08:.2f} 0) (effects (font (size 1.27 1.27))))
\t\t(property "Value" "Conector Sinal ESC" (at {j2_x:.2f} {j2_y+6.35:.2f} 0) (effects (font (size 1.27 1.27))))
\t\t(property "Footprint" "Connector_PinHeader_2.54mm:PinHeader_1x03_P2.54mm_Vertical" (at {j2_x:.2f} {j2_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(pin "1" (uuid "{uid()}"))
\t\t(pin "2" (uuid "{uid()}"))
\t\t(pin "3" (uuid "{uid()}"))
\t\t(instances (project "{PROJECT_NAME}" (path "/{SHEET_UUID}" (reference "J2") (unit 1))))
\t)""")

    # Pinos J2 (X = 177.80 - 5.08 = 172.72)
    # Pin 1 (PWM): py = 167.64 - 2.54 = 165.10
    wire(172.72, 165.10, 162.56, 165.10)
    label("PWM_ESC", 162.56, 165.10, rot=180, justify="right bottom")

    # Pin 2 (5V BEC NC): py = 167.64
    nc(172.72, 167.64)

    # Pin 3 (GND Sinal): py = 167.64 + 2.54 = 170.18
    wire(172.72, 170.18, 162.56, 170.18)
    pwr_sym("power:GND", "GND", 162.56, 170.18)

    # 8. J4 - Motor BLDC Trifásico (3 pinos)
    j4_x, j4_y = 228.60, 167.64
    symbols.append(f"""\t(symbol
\t\t(lib_id "Connector_Generic:Conn_01x03")
\t\t(at {j4_x:.2f} {j4_y:.2f} 0)
\t\t(unit 1)
\t\t(exclude_from_sim no)
\t\t(in_bom yes)
\t\t(on_board yes)
\t\t(uuid "{uid()}")
\t\t(property "Reference" "J4" (at {j4_x:.2f} {j4_y-5.08:.2f} 0) (effects (font (size 1.27 1.27))))
\t\t(property "Value" "Fases BLDC (A, B, C)" (at {j4_x:.2f} {j4_y+6.35:.2f} 0) (effects (font (size 1.27 1.27))))
\t\t(property "Footprint" "Connector_PinHeader_2.54mm:PinHeader_1x03_P2.54mm_Vertical" (at {j4_x:.2f} {j4_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(pin "1" (uuid "{uid()}"))
\t\t(pin "2" (uuid "{uid()}"))
\t\t(pin "3" (uuid "{uid()}"))
\t\t(instances (project "{PROJECT_NAME}" (path "/{SHEET_UUID}" (reference "J4") (unit 1))))
\t)""")

    # Pinos J4 (X = 228.60 - 5.08 = 223.52)
    # Pin 1 (Fase A): py = 165.10
    wire(223.52, 165.10, 213.36, 165.10)
    label("BLDC_PHASE_A", 213.36, 165.10, rot=180, justify="right bottom")

    # Pin 2 (Fase B): py = 167.64
    wire(223.52, 167.64, 213.36, 167.64)
    label("BLDC_PHASE_B", 213.36, 167.64, rot=180, justify="right bottom")

    # Pin 3 (Fase C): py = 170.18
    wire(223.52, 170.18, 213.36, 170.18)
    label("BLDC_PHASE_C", 213.36, 170.18, rot=180, justify="right bottom")

    # Montagem final
    lib_symbols_str = get_lib_symbols()
    texts_str = "\n".join(texts)
    wires_str = "\n".join(wires)
    labels_str = "\n".join(labels)
    ncs_str = "\n".join(ncs)
    symbols_str = "\n".join(symbols)

    sch_content = f"""(kicad_sch
\t(version 20260306)
\t(generator "eeschema")
\t(generator_version "10.0")
\t(uuid "{SHEET_UUID}")
\t(paper "A4")
\t(title_block
\t\t(title "Bancada de Ensaio Vibratório - ESP32 + ADXL345 + LCD 16x2 + ESC")
\t\t(date "2026-10-23")
\t\t(rev "v0.3")
\t\t(company "Projeto Integrador IFSC - Equipe Ad Astra")
\t\t(comment 1 "Circuito de Atuação, Telemetria I2C e Interface Local LCD 16x2")
\t)
\t(lib_symbols
{lib_symbols_str}
\t)
{texts_str}
{wires_str}
{labels_str}
{ncs_str}
{symbols_str}
\t(sheet_instances
\t\t(path "/" (page "1"))
\t)
\t(embedded_fonts no)
)
"""
    with open(SCH_PATH, "w", encoding="utf-8") as f:
        f.write(sch_content)
    print("-> Arquivo .kicad_sch gravado com sucesso.")

def run_checks_and_exports():
    print("\n--- ETAPA 1: Exportar Netlist e verificar conexões ---")
    r_net = subprocess.run([KICAD_CLI, "sch", "export", "netlist", "--output", NET_PATH, SCH_PATH], capture_output=True, text=True)
    if r_net.returncode == 0:
        print(f"-> Netlist gerado: {NET_PATH}")
    else:
        print(f"-> Erro ao gerar netlist:\n{r_net.stderr}")
        return False

    print("\n--- ETAPA 2: Executar Electrical Rules Check (ERC) ---")
    r_erc = subprocess.run([KICAD_CLI, "sch", "erc", "--severity-all", "--output", ERC_PATH, SCH_PATH], capture_output=True, text=True)
    with open(ERC_PATH, "r", encoding="utf-8") as f:
        erc_report = f.read()
    print(erc_report)

    print("\n--- ETAPA 3: Exportar PDF e SVG para pré-visualização ---")
    r_pdf = subprocess.run([KICAD_CLI, "sch", "export", "pdf", "--output", PDF_PATH, SCH_PATH], capture_output=True, text=True)
    if r_pdf.returncode == 0:
        print(f"-> PDF gerado na pasta da placa: {PDF_PATH}")
    else:
        print(f"-> Erro PDF: {r_pdf.stderr}")

    r_svg = subprocess.run([KICAD_CLI, "sch", "export", "svg", "--output", SVG_DIR, SCH_PATH], capture_output=True, text=True)
    if r_svg.returncode == 0:
        print(f"-> SVG gerado na pasta da placa: {SVG_DIR}")
    else:
        print(f"-> Erro SVG: {r_svg.stderr}")

    export_sch_dir = os.path.join(EXPORTS_DIR, "schematics")
    os.makedirs(export_sch_dir, exist_ok=True)
    central_pdf = os.path.join(export_sch_dir, "02_esc_lcd_adxl345.pdf")
    subprocess.run([KICAD_CLI, "sch", "export", "pdf", "--output", central_pdf, SCH_PATH], capture_output=True, text=True)
    print(f"-> PDF copiado para hardware/exports/schematics/: {central_pdf}")

    return True

if __name__ == "__main__":
    build_schematic_file()
    run_checks_and_exports()
