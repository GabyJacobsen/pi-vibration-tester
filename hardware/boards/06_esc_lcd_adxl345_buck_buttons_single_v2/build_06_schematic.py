"""
Gerador automatizado do esquemático KiCad 10 para a Bancada de Ensaios Vibratórios OBSAT v5.0 (Face Simples / Single-Layer):
ESP32 DevKit V1 (38P), Chave Gangorra KCD1, Step-Down LM2596, Joystick Analógico,
Display LCD 16x2 I2C, Acelerômetro ADXL345 (GY-291), ESC Unidirecional e Motor BLDC 1806.
"""

import os
import sys
import uuid
import subprocess

PROJECT_DIR = os.path.dirname(os.path.abspath(__file__))
PROJECT_NAME = "06_esc_lcd_adxl345_buck_buttons_single_v2"
SCH_PATH = os.path.join(PROJECT_DIR, f"{PROJECT_NAME}.kicad_sch")
NET_PATH = os.path.join(PROJECT_DIR, f"{PROJECT_NAME}.net")
ERC_PATH = os.path.join(PROJECT_DIR, f"{PROJECT_NAME}-erc.rpt")

KICAD_CLI = r"C:\Program Files\KiCad\10.0\bin\kicad-cli.exe"
SYM_DIR = r"C:\Program Files\KiCad\10.0\share\kicad\symbols"

SHEET_UUID = "425b483a-49b1-43fa-bed7-7a8193deec21"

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
    pwr_3v3 = extract_lib_symbol("+3V3", "power.kicad_sym", "power")
    pwr_5v = extract_lib_symbol("+5V", "power.kicad_sym", "power")
    pwr_12v = extract_lib_symbol("+12V", "power.kicad_sym", "power")
    pwr_gnd = extract_lib_symbol("GND", "power.kicad_sym", "power")
    pwr_flg = extract_lib_symbol("PWR_FLAG", "power.kicad_sym", "power")
    c_pol = extract_lib_symbol("C_Polarized", "Device.kicad_sym", "Device")
    conn_02 = extract_lib_symbol("Conn_01x02", "Connector_Generic.kicad_sym", "Connector_Generic")
    conn_03 = extract_lib_symbol("Conn_01x03", "Connector_Generic.kicad_sym", "Connector_Generic")
    conn_05 = extract_lib_symbol("Conn_01x05", "Connector_Generic.kicad_sym", "Connector_Generic")
    sw_spst = extract_lib_symbol("SW_SPST", "Switch.kicad_sym", "Switch")

    esp32_devkit = """\t(symbol "ESP32_DevKit_V1_38P"
\t\t(pin_names (offset 1.016))
\t\t(exclude_from_sim no)
\t\t(in_bom yes)
\t\t(on_board yes)
\t\t(property "Reference" "U" (at 0 27.94 0) (effects (font (size 1.27 1.27))))
\t\t(property "Value" "ESP32 DevKit V1 (38P)" (at 0 -27.94 0) (effects (font (size 1.27 1.27))))
\t\t(property "Footprint" "Module:ESP32_DEVKIT_V1_38PIN" (at 0 0 0) (hide yes) (effects (font (size 1.27 1.27))))
\t\t(property "Description" "ESP32 DevKit V1 (38-pin DIP layout)" (at 0 0 0) (hide yes) (effects (font (size 1.27 1.27))))
\t\t(symbol "ESP32_DevKit_V1_38P_0_1"
\t\t\t(rectangle (start -12.70 25.40) (end 12.70 -25.40) (stroke (width 0.254) (type default)) (fill (type background)))
\t\t)
\t\t(symbol "ESP32_DevKit_V1_38P_1_1"
\t\t\t(pin power_out line (at -15.24 22.86 0) (length 2.54) (name "3V3" (effects (font (size 1.27 1.27)))) (number "1" (effects (font (size 1.27 1.27)))))
\t\t\t(pin input line (at -15.24 20.32 0) (length 2.54) (name "EN" (effects (font (size 1.27 1.27)))) (number "2" (effects (font (size 1.27 1.27)))))
\t\t\t(pin input line (at -15.24 17.78 0) (length 2.54) (name "VP/GPIO36" (effects (font (size 1.27 1.27)))) (number "3" (effects (font (size 1.27 1.27)))))
\t\t\t(pin input line (at -15.24 15.24 0) (length 2.54) (name "VN/GPIO39" (effects (font (size 1.27 1.27)))) (number "4" (effects (font (size 1.27 1.27)))))
\t\t\t(pin input line (at -15.24 12.70 0) (length 2.54) (name "GPIO34" (effects (font (size 1.27 1.27)))) (number "5" (effects (font (size 1.27 1.27)))))
\t\t\t(pin input line (at -15.24 10.16 0) (length 2.54) (name "GPIO35" (effects (font (size 1.27 1.27)))) (number "6" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at -15.24 7.62 0) (length 2.54) (name "GPIO32" (effects (font (size 1.27 1.27)))) (number "7" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at -15.24 5.08 0) (length 2.54) (name "GPIO33" (effects (font (size 1.27 1.27)))) (number "8" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at -15.24 2.54 0) (length 2.54) (name "GPIO25" (effects (font (size 1.27 1.27)))) (number "9" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at -15.24 0.00 0) (length 2.54) (name "GPIO26" (effects (font (size 1.27 1.27)))) (number "10" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at -15.24 -2.54 0) (length 2.54) (name "GPIO27" (effects (font (size 1.27 1.27)))) (number "11" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at -15.24 -5.08 0) (length 2.54) (name "GPIO14" (effects (font (size 1.27 1.27)))) (number "12" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at -15.24 -7.62 0) (length 2.54) (name "GPIO12" (effects (font (size 1.27 1.27)))) (number "13" (effects (font (size 1.27 1.27)))))
\t\t\t(pin power_in line (at -15.24 -10.16 0) (length 2.54) (name "GND" (effects (font (size 1.27 1.27)))) (number "14" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at -15.24 -12.70 0) (length 2.54) (name "GPIO13" (effects (font (size 1.27 1.27)))) (number "15" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at -15.24 -15.24 0) (length 2.54) (name "D2/GPIO9" (effects (font (size 1.27 1.27)))) (number "16" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at -15.24 -17.78 0) (length 2.54) (name "D3/GPIO10" (effects (font (size 1.27 1.27)))) (number "17" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at -15.24 -20.32 0) (length 2.54) (name "CMD/GPIO11" (effects (font (size 1.27 1.27)))) (number "18" (effects (font (size 1.27 1.27)))))
\t\t\t(pin power_in line (at -15.24 -22.86 0) (length 2.54) (name "5V" (effects (font (size 1.27 1.27)))) (number "19" (effects (font (size 1.27 1.27)))))
\t\t\t(pin power_in line (at 15.24 22.86 180) (length 2.54) (name "GND" (effects (font (size 1.27 1.27)))) (number "20" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at 15.24 20.32 180) (length 2.54) (name "GPIO23" (effects (font (size 1.27 1.27)))) (number "21" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at 15.24 17.78 180) (length 2.54) (name "GPIO22" (effects (font (size 1.27 1.27)))) (number "22" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at 15.24 15.24 180) (length 2.54) (name "TX0/GPIO1" (effects (font (size 1.27 1.27)))) (number "23" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at 15.24 12.70 180) (length 2.54) (name "RX0/GPIO3" (effects (font (size 1.27 1.27)))) (number "24" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at 15.24 10.16 180) (length 2.54) (name "GPIO21" (effects (font (size 1.27 1.27)))) (number "25" (effects (font (size 1.27 1.27)))))
\t\t\t(pin power_in line (at 15.24 7.62 180) (length 2.54) (name "GND" (effects (font (size 1.27 1.27)))) (number "26" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at 15.24 5.08 180) (length 2.54) (name "GPIO19" (effects (font (size 1.27 1.27)))) (number "27" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at 15.24 2.54 180) (length 2.54) (name "GPIO18" (effects (font (size 1.27 1.27)))) (number "28" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at 15.24 0.00 180) (length 2.54) (name "GPIO5" (effects (font (size 1.27 1.27)))) (number "29" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at 15.24 -2.54 180) (length 2.54) (name "GPIO17" (effects (font (size 1.27 1.27)))) (number "30" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at 15.24 -5.08 180) (length 2.54) (name "GPIO16" (effects (font (size 1.27 1.27)))) (number "31" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at 15.24 -7.62 180) (length 2.54) (name "GPIO4" (effects (font (size 1.27 1.27)))) (number "32" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at 15.24 -10.16 180) (length 2.54) (name "GPIO0" (effects (font (size 1.27 1.27)))) (number "33" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at 15.24 -12.70 180) (length 2.54) (name "GPIO2" (effects (font (size 1.27 1.27)))) (number "34" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at 15.24 -15.24 180) (length 2.54) (name "GPIO15" (effects (font (size 1.27 1.27)))) (number "35" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at 15.24 -17.78 180) (length 2.54) (name "SD1/GPIO8" (effects (font (size 1.27 1.27)))) (number "36" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at 15.24 -20.32 180) (length 2.54) (name "SD0/GPIO7" (effects (font (size 1.27 1.27)))) (number "37" (effects (font (size 1.27 1.27)))))
\t\t\t(pin bidirectional line (at 15.24 -22.86 180) (length 2.54) (name "CLK/GPIO6" (effects (font (size 1.27 1.27)))) (number "38" (effects (font (size 1.27 1.27)))))
\t\t)
\t)"""

    lm2596_buck = """\t(symbol "Module_LM2596_StepDown"
\t\t(pin_names (offset 1.016))
\t\t(exclude_from_sim no)
\t\t(in_bom yes)
\t\t(on_board yes)
\t\t(property "Reference" "VR" (at 0 8.89 0) (effects (font (size 1.27 1.27))))
\t\t(property "Value" "Módulo LM2596 Step-Down (12V -> 5V)" (at 0 -8.89 0) (effects (font (size 1.27 1.27))))
\t\t(property "Footprint" "Converter_DCDC:LM2596_StepDown_Module" (at 0 0 0) (hide yes) (effects (font (size 1.27 1.27))))
\t\t(property "Description" "Módulo Regulador Buck DC-DC 12V para 5V 3A" (at 0 0 0) (hide yes) (effects (font (size 1.27 1.27))))
\t\t(symbol "Module_LM2596_StepDown_0_1"
\t\t\t(rectangle (start -10.16 7.62) (end 10.16 -7.62) (stroke (width 0.254) (type default)) (fill (type background)))
\t\t)
\t\t(symbol "Module_LM2596_StepDown_1_1"
\t\t\t(pin power_in line (at -12.70 2.54 0) (length 2.54) (name "IN+" (effects (font (size 1.27 1.27)))) (number "1" (effects (font (size 1.27 1.27)))))
\t\t\t(pin power_in line (at -12.70 -2.54 0) (length 2.54) (name "IN-" (effects (font (size 1.27 1.27)))) (number "2" (effects (font (size 1.27 1.27)))))
\t\t\t(pin power_out line (at 12.70 2.54 180) (length 2.54) (name "OUT+" (effects (font (size 1.27 1.27)))) (number "3" (effects (font (size 1.27 1.27)))))
\t\t\t(pin power_in line (at 12.70 -2.54 180) (length 2.54) (name "OUT-" (effects (font (size 1.27 1.27)))) (number "4" (effects (font (size 1.27 1.27)))))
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
			(pin input line (at 12.7 7.62 180) (length 2.54) (name "SCL" (effects (font (size 1.27 1.27)))) (number "5" (effects (font (size 1.27 1.27)))))
			(pin bidirectional line (at 12.7 2.54 180) (length 2.54) (name "SDA" (effects (font (size 1.27 1.27)))) (number "6" (effects (font (size 1.27 1.27)))))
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
\t\t(property "Value" "Display LCD 16x2 I2C (PCF8574)" (at 0 -7.62 0) (effects (font (size 1.27 1.27))))
\t\t(property "Footprint" "Connector_PinHeader_2.54mm:PinHeader_1x04_P2.54mm_Vertical" (at 0 0 0) (hide yes) (effects (font (size 1.27 1.27))))
\t\t(property "Description" "Display LCD alfanumérico 16x2 com interface I2C PCF8574" (at 0 0 0) (hide yes) (effects (font (size 1.27 1.27))))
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

    return f"{esp32_devkit}\n{lm2596_buck}\n{adxl345}\n{lcd}\n{conn_02}\n{conn_03}\n{conn_05}\n{sw_spst}\n{c_pol}\n{pwr_3v3}\n{pwr_5v}\n{pwr_12v}\n{pwr_gnd}\n{pwr_flg}"

def build_schematic_file():
    wires = []
    labels = []
    no_connects = []
    texts = []
    symbols = []

    def wire(x1, y1, x2, y2):
        wires.append(f"""\t(wire
\t\t(pts (xy {x1:.2f} {y1:.2f}) (xy {x2:.2f} {y2:.2f}))
\t\t(stroke (width 0) (type default))
\t\t(uuid "{uid()}")
\t)""")

    def label(name, x, y, rot=0, justify="left bottom"):
        labels.append(f"""\t(label "{name}"
\t\t(at {x:.2f} {y:.2f} {rot})
\t\t(fields_autoplaced yes)
\t\t(effects (font (size 1.27 1.27)) (justify {justify}))
\t\t(uuid "{uid()}")
\t)""")

    def nc(x, y):
        no_connects.append(f'\t(no_connect (at {x:.2f} {y:.2f}) (uuid "{uid()}"))')

    def text(t, x, y, size=2.2):
        texts.append(f"""\t(text "{t}"
\t\t(at {x:.2f} {y:.2f} 0)
\t\t(effects (font (size {size:.2f} {size:.2f}) (bold yes)) (justify left bottom))
\t\t(uuid "{uid()}")
\t)""")

    def pwr_sym(lib_id, val, x, y):
        u_sym = uid()
        ref_y = y - 2.54
        val_y = y - 1.27 if val != "GND" else y + 2.54
        symbols.append(f"""\t(symbol
\t\t(lib_id "{lib_id}")
\t\t(at {x:.2f} {y:.2f} 0)
\t\t(unit 1)
\t\t(exclude_from_sim no)
\t\t(in_bom yes)
\t\t(on_board yes)
\t\t(dnp no)
\t\t(uuid "{u_sym}")
\t\t(property "Reference" "#PWR" (at {x:.2f} {ref_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(property "Value" "{val}" (at {x:.2f} {val_y:.2f} 0) (effects (font (size 1.27 1.27))))
\t\t(property "Footprint" "" (at {x:.2f} {y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(property "Datasheet" "" (at {x:.2f} {y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(property "Description" "" (at {x:.2f} {y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(pin "1" (uuid "{uid()}"))
\t\t(instances
\t\t\t(project "{PROJECT_NAME}"
\t\t\t\t(path "/{SHEET_UUID}" (reference "#PWR") (unit 1))
\t\t\t)
\t\t)
\t)""")

    def pwr_flg(x, y):
        u_sym = uid()
        symbols.append(f"""\t(symbol
\t\t(lib_id "power:PWR_FLAG")
\t\t(at {x:.2f} {y:.2f} 0)
\t\t(unit 1)
\t\t(exclude_from_sim no)
\t\t(in_bom yes)
\t\t(on_board yes)
\t\t(dnp no)
\t\t(uuid "{u_sym}")
\t\t(property "Reference" "#FLG" (at {x:.2f} {y-1.905:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(property "Value" "PWR_FLAG" (at {x:.2f} {y-3.81:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(property "Footprint" "" (at {x:.2f} {y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(property "Datasheet" "" (at {x:.2f} {y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(property "Description" "" (at {x:.2f} {y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(pin "1" (uuid "{uid()}"))
\t\t(instances
\t\t\t(project "{PROJECT_NAME}"
\t\t\t\t(path "/{SHEET_UUID}" (reference "#FLG") (unit 1))
\t\t\t)
\t\t)
\t)""")

    # =========================================================================
    # TÍTULOS DOS BLOCOS FUNCIONAIS
    # =========================================================================
    text("1. ALIMENTAÇÃO PRINCIPAL, CHAVE GERAL E REGULAÇÃO (12V / 5V)", 25.40, 26.67, 2.0)
    text("2. CONTROLE CENTRAL: ESP32 DEVKIT V1 (38 PINOS)", 105.00, 85.00, 2.0)
    text("3. NAVEGAÇÃO IHM: JOYSTICK ANALÓGICO (ADC1 / 3V3)", 25.40, 95.00, 2.0)
    text("4. PERIFÉRICOS I2C: DISPLAY LCD 16x2 E ACELERÔMETRO ADXL345", 175.00, 26.67, 2.0)
    text("5. POTÊNCIA E ATUAÇÃO: ESC E MOTOR BLDC 1806", 175.00, 118.00, 2.0)

    # =========================================================================
    # COMPONENTE J1: Jack P4 / Borne Entrada 12V (Connector_Generic:Conn_01x02)
    # =========================================================================
    j1_x, j1_y = 35.56, 45.72
    symbols.append(f"""\t(symbol
\t\t(lib_id "Connector_Generic:Conn_01x02")
\t\t(at {j1_x:.2f} {j1_y:.2f} 0)
\t\t(unit 1)
\t\t(exclude_from_sim no)
\t\t(in_bom yes)
\t\t(on_board yes)
\t\t(dnp no)
\t\t(uuid "{uid()}")
\t\t(property "Reference" "J1" (at {j1_x-3.81:.2f} {j1_y-3.81:.2f} 0) (effects (font (size 1.27 1.27))))
\t\t(property "Value" "Jack P4 / Borne 12V" (at {j1_x:.2f} {j1_y+3.81:.2f} 0) (effects (font (size 1.27 1.27))))
\t\t(property "Footprint" "TerminalBlock_Phoenix:TerminalBlock_Phoenix_MKDS-1,5-2-5.08_1x02_P5.08mm_Horizontal" (at {j1_x:.2f} {j1_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(property "Datasheet" "~" (at {j1_x:.2f} {j1_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(property "Description" "Entrada de Alimentação 12V DC da Fonte Externa" (at {j1_x:.2f} {j1_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(pin "1" (uuid "{uid()}"))
\t\t(pin "2" (uuid "{uid()}"))
\t\t(instances
\t\t\t(project "{PROJECT_NAME}"
\t\t\t\t(path "/{SHEET_UUID}" (reference "J1") (unit 1))
\t\t\t)
\t\t)
\t)""")

    # J1 Pin 1 (+12V_IN): px = 30.48, py = 45.72
    # Conecta diretamente à entrada da chave KCD1 Pin 1 (45.72, 45.72)
    wire(30.48, 45.72, 45.72, 45.72)
    label("+12V_RAW", 38.10, 45.72)

    # J1 Pin 2 (GND): px = 30.48, py = 48.26 (45.72 + 2.54)
    wire(30.48, 48.26, 25.40, 48.26)
    pwr_sym("power:GND", "GND", 25.40, 48.26)
    wire(25.40, 48.26, 25.40, 53.34)
    pwr_flg(25.40, 53.34) # PWR_FLAG no GND comum

    # =========================================================================
    # COMPONENTE SW1: Chave Geral KCD1 (Switch:SW_SPST)
    # =========================================================================
    sw1_x, sw1_y = 50.80, 45.72
    symbols.append(f"""\t(symbol
\t\t(lib_id "Switch:SW_SPST")
\t\t(at {sw1_x:.2f} {sw1_y:.2f} 0)
\t\t(unit 1)
\t\t(exclude_from_sim no)
\t\t(in_bom yes)
\t\t(on_board yes)
\t\t(dnp no)
\t\t(uuid "{uid()}")
\t\t(property "Reference" "SW1" (at {sw1_x:.2f} {sw1_y-3.81:.2f} 0) (effects (font (size 1.27 1.27))))
\t\t(property "Value" "Chave Gangorra KCD1 (2P)" (at {sw1_x:.2f} {sw1_y+3.81:.2f} 0) (effects (font (size 1.27 1.27))))
\t\t(property "Footprint" "TerminalBlock_Phoenix:TerminalBlock_Phoenix_MKDS-1,5-2-5.08_1x02_P5.08mm_Horizontal" (at {sw1_x:.2f} {sw1_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(property "Datasheet" "~" (at {sw1_x:.2f} {sw1_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(property "Description" "Interruptor Geral Liga/Desliga da Bancada" (at {sw1_x:.2f} {sw1_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(pin "1" (uuid "{uid()}"))
\t\t(pin "2" (uuid "{uid()}"))
\t\t(instances
\t\t\t(project "{PROJECT_NAME}"
\t\t\t\t(path "/{SHEET_UUID}" (reference "SW1") (unit 1))
\t\t\t)
\t\t)
\t)""")

    # SW1 Pin 1: (50.80 - 5.08 = 45.72, 45.72) -> já conectado ao J1 Pin 1
    # SW1 Pin 2: (50.80 + 5.08 = 55.88, 45.72) -> Saída Chaveada +12V_SWITCHED
    wire(55.88, 45.72, 68.58, 45.72)
    label("+12V_SWITCHED", 60.96, 45.72)
    wire(60.96, 45.72, 60.96, 38.10)
    pwr_flg(60.96, 38.10) # PWR_FLAG na rede +12V_SWITCHED!

    # =========================================================================
    # COMPONENTE C1: Capacitor Polarizado 470uF / 50V (Device:C_Polarized)
    # =========================================================================
    c1_x, c1_y = 68.58, 53.34
    symbols.append(f"""\t(symbol
\t\t(lib_id "Device:C_Polarized")
\t\t(at {c1_x:.2f} {c1_y:.2f} 0)
\t\t(unit 1)
\t\t(exclude_from_sim no)
\t\t(in_bom yes)
\t\t(on_board yes)
\t\t(dnp no)
\t\t(uuid "{uid()}")
\t\t(property "Reference" "C1" (at {c1_x+3.81:.2f} {c1_y-2.54:.2f} 0) (effects (font (size 1.27 1.27))))
\t\t(property "Value" "470uF / 50V" (at {c1_x+3.81:.2f} {c1_y+2.54:.2f} 0) (effects (font (size 1.27 1.27))))
\t\t(property "Footprint" "Capacitor_THT:CP_Radial_D12.5mm_P5.00mm" (at {c1_x:.2f} {c1_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(property "Datasheet" "~" (at {c1_x:.2f} {c1_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(property "Description" "Capacitor Eletrolítico de Filtragem / Buffer da Malha 12V" (at {c1_x:.2f} {c1_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(pin "1" (uuid "{uid()}"))
\t\t(pin "2" (uuid "{uid()}"))
\t\t(instances
\t\t\t(project "{PROJECT_NAME}"
\t\t\t\t(path "/{SHEET_UUID}" (reference "C1") (unit 1))
\t\t\t)
\t\t)
\t)""")

    # C1 Pin 1 (+): (68.58, 53.34 - 3.81 = 49.53) -> liga em +12V_SWITCHED
    wire(68.58, 45.72, 68.58, 49.53)
    wire(68.58, 45.72, 83.82, 45.72) # segue para VR1 Pin 1

    # C1 Pin 2 (-): (68.58, 53.34 + 3.81 = 57.15) -> liga em GND
    wire(68.58, 57.15, 68.58, 62.23)
    pwr_sym("power:GND", "GND", 68.58, 62.23)

    # =========================================================================
    # COMPONENTE VR1: Módulo Step-Down LM2596 (Module_LM2596_StepDown)
    # =========================================================================
    vr1_x, vr1_y = 96.52, 49.53
    symbols.append(f"""\t(symbol
\t\t(lib_id "Module_LM2596_StepDown")
\t\t(at {vr1_x:.2f} {vr1_y:.2f} 0)
\t\t(unit 1)
\t\t(exclude_from_sim no)
\t\t(in_bom yes)
\t\t(on_board yes)
\t\t(dnp no)
\t\t(uuid "{uid()}")
\t\t(property "Reference" "VR1" (at {vr1_x:.2f} {vr1_y-8.89:.2f} 0) (effects (font (size 1.27 1.27))))
\t\t(property "Value" "Módulo LM2596 (12V -> 5V)" (at {vr1_x:.2f} {vr1_y+8.89:.2f} 0) (effects (font (size 1.27 1.27))))
\t\t(property "Footprint" "Converter_DCDC:LM2596_StepDown_Module" (at {vr1_x:.2f} {vr1_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(property "Datasheet" "https://www.ti.com/lit/ds/symlink/lm2596.pdf" (at {vr1_x:.2f} {vr1_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(property "Description" "Conversor Buck DC-DC 12V para 5V 3A com Potenciômetro Multivoltas" (at {vr1_x:.2f} {vr1_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(pin "1" (uuid "{uid()}"))
\t\t(pin "2" (uuid "{uid()}"))
\t\t(pin "3" (uuid "{uid()}"))
\t\t(pin "4" (uuid "{uid()}"))
\t\t(instances
\t\t\t(project "{PROJECT_NAME}"
\t\t\t\t(path "/{SHEET_UUID}" (reference "VR1") (unit 1))
\t\t\t)
\t\t)
\t)""")

    # VR1 Pin 1 (IN+): (px = 96.52 - 12.70 = 83.82, py = 49.53 - 2.54 = 46.99)
    wire(83.82, 45.72, 83.82, 46.99)

    # VR1 Pin 2 (IN-): (px = 83.82, py = 49.53 + 2.54 = 52.07)
    wire(83.82, 52.07, 78.74, 52.07)
    pwr_sym("power:GND", "GND", 78.74, 52.07)

    # VR1 Pin 3 (OUT+): (px = 96.52 + 12.70 = 109.22, py = 49.53 - 2.54 = 46.99)
    wire(109.22, 46.99, 116.84, 46.99)
    pwr_sym("power:+5V", "+5V", 116.84, 46.99)

    # VR1 Pin 4 (OUT-): (px = 109.22, py = 49.53 + 2.54 = 52.07)
    wire(109.22, 52.07, 116.84, 52.07)
    pwr_sym("power:GND", "GND", 116.84, 52.07)

    # =========================================================================
    # COMPONENTE JOY1: Módulo Joystick Analógico (Connector_Generic:Conn_01x05)
    # =========================================================================
    joy_x, joy_y = 50.80, 119.38
    symbols.append(f"""\t(symbol
\t\t(lib_id "Connector_Generic:Conn_01x05")
\t\t(at {joy_x:.2f} {joy_y:.2f} 0)
\t\t(unit 1)
\t\t(exclude_from_sim no)
\t\t(in_bom yes)
\t\t(on_board yes)
\t\t(dnp no)
\t\t(uuid "{uid()}")
\t\t(property "Reference" "JOY1" (at {joy_x-3.81:.2f} {joy_y-7.62:.2f} 0) (effects (font (size 1.27 1.27))))
\t\t(property "Value" "Módulo Joystick (VRx, VRy, SW)" (at {joy_x:.2f} {joy_y+7.62:.2f} 0) (effects (font (size 1.27 1.27))))
\t\t(property "Footprint" "Connector_PinHeader_2.54mm:PinHeader_1x05_P2.54mm_Vertical" (at {joy_x:.2f} {joy_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(property "Datasheet" "~" (at {joy_x:.2f} {joy_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(property "Description" "Módulo Joystick Analógico de 2 Eixos com Pushbutton para IHM Autônoma" (at {joy_x:.2f} {joy_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(pin "1" (uuid "{uid()}"))
\t\t(pin "2" (uuid "{uid()}"))
\t\t(pin "3" (uuid "{uid()}"))
\t\t(pin "4" (uuid "{uid()}"))
\t\t(pin "5" (uuid "{uid()}"))
\t\t(instances
\t\t\t(project "{PROJECT_NAME}"
\t\t\t\t(path "/{SHEET_UUID}" (reference "JOY1") (unit 1))
\t\t\t)
\t\t)
\t)""")

    # Pinos no lado esquerdo do Conn_01x05 (px = 50.80 - 5.08 = 45.72):
    # Pin 1 (GND): py = 119.38 - 5.08 = 114.30
    wire(45.72, 114.30, 35.56, 114.30)
    pwr_sym("power:GND", "GND", 35.56, 114.30)

    # Pin 2 (VCC / 3V3): py = 119.38 - 2.54 = 116.84
    wire(45.72, 116.84, 35.56, 116.84)
    pwr_sym("power:+3V3", "+3V3", 35.56, 116.84)

    # Pin 3 (VRx): py = 119.38
    wire(45.72, 119.38, 35.56, 119.38)
    wire(35.56, 119.38, 35.56, 127.00)
    wire(35.56, 127.00, 68.58, 127.00)
    label("JOY_X", 68.58, 127.00)

    # Pin 4 (VRy): py = 119.38 + 2.54 = 121.92
    wire(45.72, 121.92, 40.64, 121.92)
    wire(40.64, 121.92, 40.64, 129.54)
    wire(40.64, 129.54, 68.58, 129.54)
    label("JOY_Y", 68.58, 129.54)

    # Pin 5 (SW): py = 119.38 + 5.08 = 124.46
    wire(45.72, 124.46, 68.58, 124.46)
    label("JOY_SW", 68.58, 124.46)

    # =========================================================================
    # COMPONENTE U1: ESP32 DevKit V1 (38P) (ESP32_DevKit_V1_38P)
    u1_x, u1_y = 129.54, 129.54
    symbols.append(f"""\t(symbol
\t\t(lib_id "ESP32_DevKit_V1_38P")
\t\t(at {u1_x:.2f} {u1_y:.2f} 0)
\t\t(unit 1)
\t\t(exclude_from_sim no)
\t\t(in_bom yes)
\t\t(on_board yes)
\t\t(dnp no)
\t\t(uuid "{uid()}")
\t\t(property "Reference" "U1" (at {u1_x:.2f} {u1_y-27.94:.2f} 0) (effects (font (size 1.27 1.27))))
\t\t(property "Value" "ESP32 DevKit V1 (38P)" (at {u1_x:.2f} {u1_y+27.94:.2f} 0) (effects (font (size 1.27 1.27))))
\t\t(property "Footprint" "Module:ESP32_DEVKIT_V1_38PIN" (at {u1_x:.2f} {u1_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(property "Datasheet" "https://docs.espressif.com/projects/esp-idf/en/latest/esp32/hw-reference/esp32/get-started-devkit-v1.html" (at {u1_x:.2f} {u1_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(property "Description" "Placa de Desenvolvimento ESP32 DevKit V1 de 38 Pinos" (at {u1_x:.2f} {u1_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
""" + "\n".join([f'\t\t(pin "{p}" (uuid "{uid()}"))' for p in range(1, 39)]) + f"""
\t\t(instances
\t\t\t(project "04_esc_lcd_adxl345_buck_buttons"
\t\t\t\t(path "/{SHEET_UUID}" (reference "U1") (unit 1))
\t\t\t)
\t\t)
\t)""")

    # PINOS DO LADO ESQUERDO DA ESP32 (px = 129.54 - 15.24 = 114.30)
    # Pin 1: 3V3 (py = 129.54 - 22.86 = 106.68)
    wire(114.30, 106.68, 104.14, 106.68)
    pwr_sym("power:+3V3", "+3V3", 104.14, 106.68)

    # Pin 2: EN (py = 129.54 - 20.32 = 109.22)
    nc(114.30, 109.22)
    # Pin 3: VP / GPIO36 (py = 129.54 - 17.78 = 111.76)
    nc(114.30, 111.76)
    # Pin 4: VN / GPIO39 (py = 129.54 - 15.24 = 114.30)
    nc(114.30, 114.30)

    # Pin 5: GPIO34 (VRx Joystick) (py = 129.54 - 12.70 = 116.84)
    wire(114.30, 116.84, 104.14, 116.84)
    label("JOY_X", 104.14, 116.84, rot=180, justify="right bottom")

    # Pin 6: GPIO35 (VRy Joystick) (py = 129.54 - 10.16 = 119.38)
    wire(114.30, 119.38, 104.14, 119.38)
    label("JOY_Y", 104.14, 119.38, rot=180, justify="right bottom")

    # Pin 7: GPIO32 (SW Joystick) (py = 129.54 - 7.62 = 121.92)
    wire(114.30, 121.92, 104.14, 121.92)
    label("JOY_SW", 104.14, 121.92, rot=180, justify="right bottom")

    # Pinos 8 a 13: NC (GPIO33, 25, 26, 27, 14, 12)
    for py_offset in [5.08, 2.54, 0.00, -2.54, -5.08, -7.62]:
        nc(114.30, 129.54 - py_offset)

    # Pin 14: GND (py = 129.54 - (-10.16) = 139.70)
    wire(114.30, 139.70, 106.68, 139.70)
    pwr_sym("power:GND", "GND", 106.68, 139.70)

    # Pin 15: GPIO13 (PWM_ESC) (py = 129.54 - (-12.70) = 142.24)
    wire(114.30, 142.24, 104.14, 142.24)
    label("PWM_ESC", 104.14, 142.24, rot=180, justify="right bottom")

    # Pinos 16 a 18: NC (D2, D3, CMD)
    for py_offset in [-15.24, -17.78, -20.32]:
        nc(114.30, 129.54 - py_offset)

    # Pin 19: 5V (VIN do LM2596) (py = 129.54 - (-22.86) = 152.40)
    wire(114.30, 152.40, 106.68, 152.40)
    pwr_sym("power:+5V", "+5V", 106.68, 152.40)

    # PINOS DO LADO DIREITO DA ESP32 (px = 129.54 + 15.24 = 144.78)
    # Pin 20: GND (py = 129.54 - 22.86 = 106.68)
    wire(144.78, 106.68, 152.40, 106.68)
    pwr_sym("power:GND", "GND", 152.40, 106.68)

    # Pin 21: GPIO23 (py = 129.54 - 20.32 = 109.22)
    nc(144.78, 109.22)

    # Pin 22: GPIO22 (I2C_SCL) (py = 129.54 - 17.78 = 111.76)
    wire(144.78, 111.76, 154.94, 111.76)
    label("I2C_SCL", 154.94, 111.76)

    # Pins 23, 24: TX0, RX0 (py = 114.30, 116.84)
    nc(144.78, 114.30)
    nc(144.78, 116.84)

    # Pin 25: GPIO21 (I2C_SDA) (py = 129.54 - 10.16 = 119.38)
    wire(144.78, 119.38, 154.94, 119.38)
    label("I2C_SDA", 154.94, 119.38)

    # Pin 26: GND (py = 129.54 - 7.62 = 121.92)
    wire(144.78, 121.92, 152.40, 121.92)
    pwr_sym("power:GND", "GND", 152.40, 121.92)

    # Pin 27: GPIO19 (py = 129.54 - 5.08 = 124.46)
    nc(144.78, 124.46)

    # Pin 28: GPIO18 (py = 129.54 - 2.54 = 127.00)
    nc(144.78, 127.00)

    # Pins 29 a 38: NC (GPIO5, 17, 16, 4, 0, 2, 15, SD1, SD0, CLK)
    for py_offset in [0.00, -2.54, -5.08, -7.62, -10.16, -12.70, -15.24, -17.78, -20.32, -22.86]:
        nc(144.78, 129.54 - py_offset)

    # =========================================================================
    # =========================================================================
    # COMPONENTE DS1: Display LCD 16x2 I2C (Display:LCD_16x2_I2C)
    # =========================================================================
    ds1_x, ds1_y = 220.98, 48.26
    symbols.append(f"""\t(symbol
\t\t(lib_id "Display:LCD_16x2_I2C")
\t\t(at {ds1_x:.2f} {ds1_y:.2f} 0)
\t\t(unit 1)
\t\t(exclude_from_sim no)
\t\t(in_bom yes)
\t\t(on_board yes)
\t\t(dnp no)
\t\t(uuid "{uid()}")
\t\t(property "Reference" "DS1" (at {ds1_x:.2f} {ds1_y-7.62:.2f} 0) (effects (font (size 1.27 1.27))))
\t\t(property "Value" "Display LCD 16x2 I2C (PCF8574)" (at {ds1_x:.2f} {ds1_y+7.62:.2f} 0) (effects (font (size 1.27 1.27))))
\t\t(property "Footprint" "Connector_PinHeader_2.54mm:PinHeader_1x04_P2.54mm_Vertical" (at {ds1_x:.2f} {ds1_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(property "Datasheet" "https://www.nxp.com/docs/en/data-sheet/PCF8574_PCF8574A.pdf" (at {ds1_x:.2f} {ds1_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(property "Description" "Display LCD 16x2 Alfanumérico com Interface I2C PCF8574" (at {ds1_x:.2f} {ds1_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(pin "1" (uuid "{uid()}"))
\t\t(pin "2" (uuid "{uid()}"))
\t\t(pin "3" (uuid "{uid()}"))
\t\t(pin "4" (uuid "{uid()}"))
\t\t(instances
\t\t\t(project "{PROJECT_NAME}"
\t\t\t\t(path "/{SHEET_UUID}" (reference "DS1") (unit 1))
\t\t\t)
\t\t)
\t)""")

    # DS1 Pin 1 (GND): (px = 220.98 - 12.70 = 208.28, py = 48.26 - 3.81 = 44.45)
    wire(208.28, 44.45, 198.12, 44.45)
    pwr_sym("power:GND", "GND", 198.12, 44.45)

    # DS1 Pin 2 (VCC): (px = 208.28, py = 48.26 - 1.27 = 46.99)
    wire(208.28, 46.99, 198.12, 46.99)
    pwr_sym("power:+5V", "+5V", 198.12, 46.99)

    # DS1 Pin 3 (SDA): (px = 208.28, py = 48.26 + 1.27 = 49.53)
    wire(208.28, 49.53, 198.12, 49.53)
    label("I2C_SDA", 198.12, 49.53, rot=180, justify="right bottom")

    # DS1 Pin 4 (SCL): (px = 208.28, py = 48.26 + 3.81 = 52.07)
    wire(208.28, 52.07, 198.12, 52.07)
    label("I2C_SCL", 198.12, 52.07, rot=180, justify="right bottom")

    # =========================================================================
    # COMPONENTE U2: Módulo Acelerômetro ADXL345 (Sensor_Motion:ADXL345)
    # =========================================================================
    u2_x, u2_y = 220.98, 83.82
    symbols.append(f"""\t(symbol
\t\t(lib_id "Sensor_Motion:ADXL345")
\t\t(at {u2_x:.2f} {u2_y:.2f} 0)
\t\t(unit 1)
\t\t(exclude_from_sim no)
\t\t(in_bom yes)
\t\t(on_board yes)
\t\t(dnp no)
\t\t(uuid "{uid()}")
\t\t(property "Reference" "U2" (at {u2_x:.2f} {u2_y-11.43:.2f} 0) (effects (font (size 1.27 1.27))))
\t\t(property "Value" "Módulo GY-291 (ADXL345)" (at {u2_x:.2f} {u2_y+11.43:.2f} 0) (effects (font (size 1.27 1.27))))
\t\t(property "Footprint" "Connector_PinHeader_2.54mm:PinHeader_1x08_P2.54mm_Vertical" (at {u2_x:.2f} {u2_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(property "Datasheet" "https://www.analog.com/media/en/technical-documentation/data-sheets/ADXL345.pdf" (at {u2_x:.2f} {u2_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(property "Description" "Acelerômetro Digital MEMS 3 Eixos 13 bits (GY-291)" (at {u2_x:.2f} {u2_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(pin "1" (uuid "{uid()}"))
\t\t(pin "2" (uuid "{uid()}"))
\t\t(pin "3" (uuid "{uid()}"))
\t\t(pin "4" (uuid "{uid()}"))
\t\t(pin "5" (uuid "{uid()}"))
\t\t(pin "6" (uuid "{uid()}"))
\t\t(pin "7" (uuid "{uid()}"))
\t\t(pin "8" (uuid "{uid()}"))
\t\t(instances
\t\t\t(project "{PROJECT_NAME}"
\t\t\t\t(path "/{SHEET_UUID}" (reference "U2") (unit 1))
\t\t\t)
\t\t)
\t)""")

    # PINOS ESQUERDOS DO ADXL345 (px = 220.98 - 12.70 = 208.28)
    # Pin 1: VCC (py = 83.82 - 7.62 = 76.20) -> 3V3
    wire(208.28, 76.20, 198.12, 76.20)
    pwr_sym("power:+3V3", "+3V3", 198.12, 76.20)

    # Pin 2: GND (py = 83.82 - 2.54 = 81.28)
    wire(208.28, 81.28, 198.12, 81.28)
    pwr_sym("power:GND", "GND", 198.12, 81.28)

    # Pin 3: CS (py = 83.82 + 2.54 = 86.36) -> 3V3 (força I2C)
    wire(208.28, 86.36, 198.12, 86.36)
    pwr_sym("power:+3V3", "+3V3", 198.12, 86.36)

    # Pin 4: SDO (py = 83.82 + 7.62 = 91.44) -> GND (força end 0x53)
    wire(208.28, 91.44, 198.12, 91.44)
    pwr_sym("power:GND", "GND", 198.12, 91.44)

    # PINOS DIREITOS DO ADXL345 (px = 220.98 + 12.70 = 233.68)
    # Pin 5: SCL (py = 83.82 - 7.62 = 76.20)
    wire(233.68, 76.20, 246.38, 76.20)
    label("I2C_SCL", 246.38, 76.20)

    # Pin 6: SDA (py = 83.82 - 2.54 = 81.28)
    wire(233.68, 81.28, 246.38, 81.28)
    label("I2C_SDA", 246.38, 81.28)

    # Pin 7: INT1 (py = 83.82 + 2.54 = 86.36)
    nc(233.68, 86.36)

    # Pin 8: INT2 (py = 83.82 + 7.62 = 91.44)
    nc(233.68, 91.44)

    # =========================================================================
    # COMPONENTE J2: Chicote Controle da ESC (Connector_Generic:Conn_01x03)
    # =========================================================================
    j2_x, j2_y = 203.20, 137.16
    symbols.append(f"""\t(symbol
\t\t(lib_id "Connector_Generic:Conn_01x03")
\t\t(at {j2_x:.2f} {j2_y:.2f} 0)
\t\t(unit 1)
\t\t(exclude_from_sim no)
\t\t(in_bom yes)
\t\t(on_board yes)
\t\t(dnp no)
\t\t(uuid "{uid()}")
\t\t(property "Reference" "J2" (at {j2_x-5.08:.2f} {j2_y-5.08:.2f} 0) (effects (font (size 1.27 1.27))))
\t\t(property "Value" "Conector Sinal ESC" (at {j2_x:.2f} {j2_y+5.08:.2f} 0) (effects (font (size 1.27 1.27))))
\t\t(property "Footprint" "Connector_PinHeader_2.54mm:PinHeader_1x03_P2.54mm_Vertical" (at {j2_x:.2f} {j2_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(property "Datasheet" "~" (at {j2_x:.2f} {j2_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(property "Description" "Conector do Chicote de Controle Servo da ESC (3 Vias)" (at {j2_x:.2f} {j2_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(pin "1" (uuid "{uid()}"))
\t\t(pin "2" (uuid "{uid()}"))
\t\t(pin "3" (uuid "{uid()}"))
\t\t(instances
\t\t\t(project "{PROJECT_NAME}"
\t\t\t\t(path "/{SHEET_UUID}" (reference "J2") (unit 1))
\t\t\t)
\t\t)
\t)""")

    # J2 Pin 1 (PWM): (px = 203.20 - 5.08 = 198.12, py = 137.16 - 2.54 = 134.62)
    wire(198.12, 134.62, 182.88, 134.62)
    label("PWM_ESC", 182.88, 134.62, rot=180, justify="right bottom")

    # J2 Pin 2 (5V BEC NC): (px = 198.12, py = 137.16)
    wire(198.12, 137.16, 193.04, 137.16)
    nc(193.04, 137.16)

    # J2 Pin 3 (GND Sinal): (px = 198.12, py = 137.16 + 2.54 = 139.70)
    wire(198.12, 139.70, 187.96, 139.70)
    pwr_sym("power:GND", "GND", 187.96, 139.70)

    # =========================================================================
    # COMPONENTE J3: Borne Potência da ESC 12V (Connector_Generic:Conn_01x02)
    # =========================================================================
    j3_x, j3_y = 203.20, 160.02
    symbols.append(f"""\t(symbol
\t\t(lib_id "Connector_Generic:Conn_01x02")
\t\t(at {j3_x:.2f} {j3_y:.2f} 0)
\t\t(unit 1)
\t\t(exclude_from_sim no)
\t\t(in_bom yes)
\t\t(on_board yes)
\t\t(dnp no)
\t\t(uuid "{uid()}")
\t\t(property "Reference" "J3" (at {j3_x-3.81:.2f} {j3_y-3.81:.2f} 0) (effects (font (size 1.27 1.27))))
\t\t(property "Value" "Potência ESC 12V" (at {j3_x:.2f} {j3_y+3.81:.2f} 0) (effects (font (size 1.27 1.27))))
\t\t(property "Footprint" "TerminalBlock_Phoenix:TerminalBlock_Phoenix_MKDS-1,5-2-5.08_1x02_P5.08mm_Horizontal" (at {j3_x:.2f} {j3_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(property "Datasheet" "~" (at {j3_x:.2f} {j3_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(property "Description" "Alimentação de Potência para a ESC (+12V Chaveado e GND)" (at {j3_x:.2f} {j3_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
\t\t(pin "1" (uuid "{uid()}"))
\t\t(pin "2" (uuid "{uid()}"))
\t\t(instances
\t\t\t(project "{PROJECT_NAME}"
\t\t\t\t(path "/{SHEET_UUID}" (reference "J3") (unit 1))
\t\t\t)
\t\t)
\t)""")

    # J3 Pin 1 (+12V_ESC): (px = 203.20 - 5.08 = 198.12, py = 160.02)
    wire(198.12, 160.02, 182.88, 160.02)
    label("+12V_SWITCHED", 182.88, 160.02, rot=180, justify="right bottom")

    # J3 Pin 2 (GND_ESC): (px = 198.12, py = 160.02 + 2.54 = 162.56)
    wire(198.12, 162.56, 187.96, 162.56)
    pwr_sym("power:GND", "GND", 187.96, 162.56)

    # =========================================================================
    # =========================================================================
    # COMPONENTE J4: Conector Trifásico do Motor BLDC (Connector_Generic:Conn_01x03)
    # NOTA: Documentação esquemática. Conexão direta externa ao ESC (não montado na PCB).
    # =========================================================================
    j4_x, j4_y = 248.92, 147.32
    symbols.append(f"""\t(symbol
		(lib_id "Connector_Generic:Conn_01x03")
		(at {j4_x:.2f} {j4_y:.2f} 0)
		(unit 1)
		(exclude_from_sim no)
		(in_bom no)
		(on_board no)
		(dnp yes)
		(uuid "{uid()}")
		(property "Reference" "J4" (at {j4_x-5.08:.2f} {j4_y-5.08:.2f} 0) (effects (font (size 1.27 1.27))))
		(property "Value" "Motor BLDC 1806 (Conexão Direta ao ESC)" (at {j4_x:.2f} {j4_y+5.08:.2f} 0) (effects (font (size 1.27 1.27))))
		(property "Footprint" "" (at {j4_x:.2f} {j4_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
		(property "Datasheet" "~" (at {j4_x:.2f} {j4_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
		(property "Description" "Ligação Direta Externa: Fases A, B, C conectadas diretamente nas saídas do ESC 30A (fora da PCB)" (at {j4_x:.2f} {j4_y:.2f} 0) (effects (font (size 1.27 1.27)) (hide yes)))
		(pin "1" (uuid "{uid()}"))
		(pin "2" (uuid "{uid()}"))
		(pin "3" (uuid "{uid()}"))
		(instances
			(project "{PROJECT_NAME}"
				(path "/{SHEET_UUID}" (reference "J4") (unit 1))
			)
		)
	)""")
    text("NOTA: Fases do motor BLDC conectam-se diretamente ao ESC 30A (fora da PCB)", 200.00, 156.00, size=1.0)

    # J4 Pin 1: (px = 248.92 - 5.08 = 243.84, py = 147.32 - 2.54 = 144.78)
    wire(243.84, 144.78, 226.06, 144.78)
    label("BLDC_PHASE_A", 226.06, 144.78, rot=180, justify="right bottom")

    # J4 Pin 2: (px = 243.84, py = 147.32)
    wire(243.84, 147.32, 226.06, 147.32)
    label("BLDC_PHASE_B", 226.06, 147.32, rot=180, justify="right bottom")

    # J4 Pin 3: (px = 243.84, py = 147.32 + 2.54 = 149.86)
    wire(243.84, 149.86, 226.06, 149.86)
    label("BLDC_PHASE_C", 226.06, 149.86, rot=180, justify="right bottom")

    # =========================================================================
    # MONTAGEM FINAL DO ESQUEMÁTICO (.kicad_sch)
    # =========================================================================
    lib_symbols_content = get_lib_symbols()
    wires_str = "\n".join(wires)
    labels_str = "\n".join(labels)
    no_connects_str = "\n".join(no_connects)
    texts_str = "\n".join(texts)
    symbols_str = "\n".join(symbols)

    sch_content = f"""(kicad_sch
\t(version 20260306)
\t(generator "eeschema")
\t(generator_version "10.0")
\t(uuid "{SHEET_UUID}")
\t(paper "A4")
\t(title_block
\t\t(title "Bancada de Ensaios Vibratórios Autônoma - OBSAT (Face Simples)")
\t\t(date "2026-10-25")
\t\t(rev "v5.2")
\t\t(company "IFSC / Ad Astra - OBSAT")
\t\t(comment 1 "Esquemático completo: ESP32, LM2596, Chave KCD1, Joystick, ADXL345, LCD 16x2 e ESC")
\t)
\t(lib_symbols
{lib_symbols_content}
\t)
{texts_str}
{wires_str}
{labels_str}
{no_connects_str}
{symbols_str}
\t(sheet_instances
\t\t(path "/" (page "1"))
\t)
\t(embedded_fonts no)
)
"""
    with open(SCH_PATH, 'w', encoding='utf-8') as f:
        f.write(sch_content)
    print(f"Esquemático gerado com sucesso em: {SCH_PATH}")

def run_checks():
    print("\n1. Compilando Netlist...")
    res_net = subprocess.run([
        KICAD_CLI, "sch", "export", "netlist",
        "--output", NET_PATH, SCH_PATH
    ], capture_output=True, text=True)

    if res_net.returncode == 0:
        print(f"-> Netlist gerado com sucesso: {NET_PATH}")
    else:
        print(f"-> Erro ao gerar netlist:\n{res_net.stderr}")

    print("\n2. Executando ERC (Electrical Rules Check)...")
    res_erc = subprocess.run([
        KICAD_CLI, "sch", "erc",
        "--severity-all",
        "--output", ERC_PATH, SCH_PATH
    ], capture_output=True, text=True)

    if os.path.exists(ERC_PATH):
        with open(ERC_PATH, 'r', encoding='utf-8') as f:
            content = f.read()
        print("-> Relatório de ERC:")
        for line in content.splitlines():
            if "Total messages" in line or "Errors" in line or "Warnings" in line:
                print("  ", line)
            elif "Error:" in line or "Warning:" in line:
                print("  ", line)
    else:
        print(f"-> Erro ao executar ERC:\n{res_erc.stderr}")

if __name__ == "__main__":
    build_schematic_file()
    run_checks()
