"""
Gerador automatizado do layout de PCB KiCad 10 para a Bancada de Ensaios Vibratórios OBSAT (ESP32 DevKit V1 30 Pinos):
- Face Simples (Single-Layer) em B.Cu para usinagem CNC LPKF (Zero Rebites).
- 1 Wire Jumper standard (JMP3) de 500 mils (12.70 mm) em Y=67.50.
- ESP32 DevKit V1 30 Pinos centralizado (Soquetes Fêmea 1x15).
- Compatibilidade mecânica 100% com furação M3 recuada em 7 mm na placa 100x85 mm.
"""

import os
import sys
import uuid
import subprocess

PROJECT_DIR = os.path.dirname(os.path.abspath(__file__))
PROJECT_NAME = "07_esc_lcd_adxl345_buck_buttons_single_v2_30p"
PCB_PATH = os.path.join(PROJECT_DIR, f"{PROJECT_NAME}.kicad_pcb")
NET_PATH = os.path.join(PROJECT_DIR, f"{PROJECT_NAME}.net")
DRC_PATH = os.path.join(PROJECT_DIR, f"{PROJECT_NAME}-drc.rpt")

KICAD_CLI = r"C:\Program Files\KiCad\10.0\bin\kicad-cli.exe"

STEP_ESP32 = "${KIPRJMOD}/3d_models/ESP-32.STEP"
STEP_LM2596 = "${KIPRJMOD}/3d_models/LM2596.step"

def uid():
    return str(uuid.uuid4())

# Offset idêntico à placa 06 para posicionamento na folha KiCad
X_OFF = 95.0
Y_OFF = 39.0
Y_SHIFT = 1.70

def parse_netlist(netlist_file):
    pin_nets = {}
    net_names = [""]
    net_map = {"": 0}

    with open(netlist_file, 'r', encoding='utf-8') as f:
        content = f.read()

    import re
    nets = re.findall(r'\(net\s+\(code\s+"?(\d+)"?\)\s+\(name\s+"([^"]+)"\)([\s\S]*?)(?=\(net|\)$)', content)
    for code_str, net_name, nodes_block in nets:
        net_names.append(net_name)
        net_code = len(net_names) - 1
        net_map[net_name] = net_code
        nodes = re.findall(r'\(node\s+\(ref\s+"([^"]+)"\)\s+\(pin\s+"([^"]+)"\)', nodes_block)
        for ref, pin in nodes:
            pin_nets[(ref, pin)] = net_name

    return pin_nets, net_names, net_map

def generate_pcb():
    pin_nets, net_names, net_map = parse_netlist(NET_PATH)
    footprints = []
    tracks = []
    silk_texts = []

    def add_mounting_hole(ref, x, y):
        xa = x + X_OFF
        ya = y + Y_OFF
        footprints.append(f"""\t(footprint "MountingHole:MountingHole_3.2mm_M3"
\t\t(layer "F.Cu") (uuid "{uid()}") (at {xa:.3f} {ya:.3f})
\t\t(property "Reference" "{ref}" (at 0 -2.5 0) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(property "Value" "MountingHole_3.2mm_M3" (at 0 2.5 0) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(pad "" np_thru_hole circle (at 0 0) (size 3.2 3.2) (drill 3.2) (layers "*.Cu" "*.Mask") (uuid "{uid()}"))
\t)""")

    def add_terminal_block_2p(ref, val, x, y, rot=180):
        xa = x + X_OFF
        ya = y + Y_OFF + Y_SHIFT
        p1_net = pin_nets.get((ref, "1"), "")
        p2_net = pin_nets.get((ref, "2"), "")
        c1 = net_map.get(p1_net, 0)
        c2 = net_map.get(p2_net, 0)
        footprints.append(f"""\t(footprint "TerminalBlock_Phoenix:TerminalBlock_Phoenix_MKDS-1,5-2-5.08_1x02_P5.08mm_Horizontal"
\t\t(layer "F.Cu") (uuid "{uid()}") (at {xa:.3f} {ya:.3f} {rot})
\t\t(property "Reference" "{ref}" (at 2.54 -5.5 {rot}) (layer "F.SilkS") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(property "Value" "{val}" (at 2.54 5.5 {rot}) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(fp_rect (start -2.54 -2.54) (end 7.62 2.54) (stroke (width 0.15) (type solid)) (fill no) (layer "F.Fab") (uuid "{uid()}"))
\t\t(pad "1" thru_hole roundrect (at 0 0 {rot}) (size 2.5 2.5) (drill 1.3) (layers "*.Cu" "*.Mask") (roundrect_rratio 0.25)
\t\t\t(net {c1} "{p1_net}") (pinfunction "1") (pintype "passive") (uuid "{uid()}"))
\t\t(pad "2" thru_hole circle (at 5.08 0 {rot}) (size 2.5 2.5) (drill 1.3) (layers "*.Cu" "*.Mask")
\t\t\t(net {c2} "{p2_net}") (pinfunction "2") (pintype "passive") (uuid "{uid()}"))
\t\t(model "${{KICAD10_3DMODEL_DIR}}/TerminalBlock_Phoenix.3dshapes/TerminalBlock_Phoenix_MKDS-1,5-2-5.08_1x02_P5.08mm_Horizontal.step"
\t\t\t(offset (xyz 0 0 0))
\t\t\t(scale (xyz 1 1 1))
\t\t\t(rotate (xyz 0 0 0))
\t\t)
\t)""")

    def add_radial_cap(ref, val, x, y, rot=0):
        xa = x + X_OFF
        ya = y + Y_OFF + Y_SHIFT
        p1_net = pin_nets.get((ref, "1"), "")
        p2_net = pin_nets.get((ref, "2"), "")
        c1 = net_map.get(p1_net, 0)
        c2 = net_map.get(p2_net, 0)
        footprints.append(f"""\t(footprint "Capacitor_THT:CP_Radial_D12.5mm_P5.00mm"
\t\t(layer "F.Cu") (uuid "{uid()}") (at {xa:.3f} {ya:.3f} {rot})
\t\t(property "Reference" "{ref}" (at 2.5 -7.5 0) (layer "F.SilkS") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(property "Value" "{val}" (at 2.5 7.5 0) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(fp_circle (center 2.5 0) (end 8.75 0) (stroke (width 0.15) (type solid)) (fill no) (layer "F.Fab") (uuid "{uid()}"))
\t\t(pad "1" thru_hole rect (at 0 0 {rot}) (size 2.2 2.2) (drill 1.0) (layers "*.Cu" "*.Mask")
\t\t\t(net {c1} "{p1_net}") (pinfunction "1") (pintype "passive") (uuid "{uid()}"))
\t\t(pad "2" thru_hole circle (at 5.0 0 {rot}) (size 2.2 2.2) (drill 1.0) (layers "*.Cu" "*.Mask")
\t\t\t(net {c2} "{p2_net}") (pinfunction "2") (pintype "passive") (uuid "{uid()}"))
\t\t(model "${{KICAD10_3DMODEL_DIR}}/Capacitor_THT.3dshapes/CP_Radial_D12.5mm_P5.00mm.step"
\t\t\t(offset (xyz 0 0 0))
\t\t\t(scale (xyz 1 1 1))
\t\t\t(rotate (xyz 0 0 0))
\t\t)
\t)""")

    def add_lm2596_module(ref, val, x, y):
        xa = x + X_OFF
        ya = y + Y_OFF + Y_SHIFT
        p1_net = pin_nets.get((ref, "1"), "")
        p2_net = pin_nets.get((ref, "2"), "")
        p3_net = pin_nets.get((ref, "3"), "")
        p4_net = pin_nets.get((ref, "4"), "")
        c1 = net_map.get(p1_net, 0)
        c2 = net_map.get(p2_net, 0)
        c3 = net_map.get(p3_net, 0)
        c4 = net_map.get(p4_net, 0)
        footprints.append(f"""\t(footprint "OBSAT_Footprints:LM2596_DC-DC_Module"
\t\t(layer "F.Cu") (uuid "{uid()}") (at {xa:.3f} {ya:.3f})
\t\t(property "Reference" "{ref}" (at 0 -13 0) (layer "F.SilkS") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(property "Value" "{val}" (at 0 13 0) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(fp_rect (start -21.5 -10.5) (end 21.5 10.5) (stroke (width 0.15) (type solid)) (fill no) (layer "F.Fab") (uuid "{uid()}"))
\t\t(pad "1" thru_hole roundrect (at -20.5 -9.25) (size 2.5 2.5) (drill 1.2) (layers "*.Cu" "*.Mask") (roundrect_rratio 0.25)
\t\t\t(net {c1} "{p1_net}") (pinfunction "IN+") (pintype "power_in") (uuid "{uid()}"))
\t\t(pad "2" thru_hole circle (at -20.5 9.25) (size 2.5 2.5) (drill 1.2) (layers "*.Cu" "*.Mask")
\t\t\t(net {c2} "{p2_net}") (pinfunction "IN-") (pintype "power_in") (uuid "{uid()}"))
\t\t(pad "3" thru_hole circle (at 20.5 -9.25) (size 2.5 2.5) (drill 1.2) (layers "*.Cu" "*.Mask")
\t\t\t(net {c3} "{p3_net}") (pinfunction "OUT+") (pintype "power_out") (uuid "{uid()}"))
\t\t(pad "4" thru_hole circle (at 20.5 9.25) (size 2.5 2.5) (drill 1.2) (layers "*.Cu" "*.Mask")
\t\t\t(net {c4} "{p4_net}") (pinfunction "OUT-") (pintype "power_out") (uuid "{uid()}"))
\t\t(model "{STEP_LM2596}"
\t\t\t(offset (xyz 4.19 -36.69 -21.8))
\t\t\t(scale (xyz 1 1 1))
\t\t\t(rotate (xyz 0 0 0))
\t\t)
\t)""")

    def add_esp32_devkit_30p(ref, val, x, y, rot=90):
        xa = x + X_OFF
        ya = y + Y_OFF + Y_SHIFT
        pads_str = []
        for i in range(15):
            pin_num = str(i + 1)
            py = -17.78 + i * 2.54
            pnet = pin_nets.get((ref, pin_num), "")
            pcode = net_map.get(pnet, 0)
            pad_shape = "roundrect" if i == 0 else "circle"
            pads_str.append(f"""\t\t(pad "{pin_num}" thru_hole {pad_shape} (at -12.70 {py:.2f}) (size 2.0 2.0) (drill 1.0) (layers "*.Cu" "*.Mask") (roundrect_rratio 0.25)
\t\t\t(net {pcode} "{pnet}") (pinfunction "{pin_num}") (pintype "passive") (uuid "{uid()}"))""")

        for i in range(15):
            pin_num = str(i + 16)
            py = -17.78 + i * 2.54
            pnet = pin_nets.get((ref, pin_num), "")
            pcode = net_map.get(pnet, 0)
            pad_shape = "roundrect" if i == 0 else "circle"
            pads_str.append(f"""\t\t(pad "{pin_num}" thru_hole {pad_shape} (at 12.70 {py:.2f}) (size 2.0 2.0) (drill 1.0) (layers "*.Cu" "*.Mask") (roundrect_rratio 0.25)
\t\t\t(net {pcode} "{pnet}") (pinfunction "{pin_num}") (pintype "passive") (uuid "{uid()}"))""")

        all_pads = "\n".join(pads_str)
        footprints.append(f"""\t(footprint "OBSAT_Footprints:DOIT_ESP32_DEVKIT_V1_30PIN"
\t\t(layer "F.Cu") (uuid "{uid()}") (at {xa:.3f} {ya:.3f} {rot})
\t\t(property "Reference" "{ref}" (at 0 -22.0 {rot}) (layer "F.SilkS") (uuid "{uid()}") (effects (font (size 1.2 1.2) (thickness 0.15))))
\t\t(property "Value" "{val}" (at 0 22.0 {rot}) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1.2 1.2) (thickness 0.15))))
\t\t(fp_rect (start -14.0 -20.0) (end 14.0 20.0) (stroke (width 0.15) (type solid)) (fill no) (layer "F.Fab") (uuid "{uid()}"))
{all_pads}
\t\t(model "${{KICAD10_3DMODEL_DIR}}/Connector_PinSocket_2.54mm.3dshapes/PinSocket_1x15_P2.54mm_Vertical.step"
\t\t\t(offset (xyz -12.70 17.78 0))
\t\t\t(scale (xyz 1 1 1))
\t\t\t(rotate (xyz 0 0 0))
\t\t)
\t\t(model "${{KICAD10_3DMODEL_DIR}}/Connector_PinSocket_2.54mm.3dshapes/PinSocket_1x15_P2.54mm_Vertical.step"
\t\t\t(offset (xyz 12.70 17.78 0))
\t\t\t(scale (xyz 1 1 1))
\t\t\t(rotate (xyz 0 0 0))
\t\t)
\t\t(model "{STEP_ESP32}"
\t\t\t(offset (xyz 6.37 4.02 -42.0))
\t\t\t(scale (xyz 1 1 1))
\t\t\t(rotate (xyz 0 0 0))
\t\t)
\t)""")

    def add_pin_header_1x_horizontal(ref, val, x, y, n_pins):
        xa = x + X_OFF
        ya = y + Y_OFF + Y_SHIFT
        pads_str = []
        for i in range(n_pins):
            pnum = str(i + 1)
            px = i * 2.54
            pnet = pin_nets.get((ref, pnum), "")
            pcode = net_map.get(pnet, 0)
            pad_shape = "roundrect" if i == 0 else "circle"
            pads_str.append(f"""\t\t(pad "{pnum}" thru_hole {pad_shape} (at {px:.2f} 0) (size 2.0 2.0) (drill 1.0) (layers "*.Cu" "*.Mask") (roundrect_rratio 0.25)
\t\t\t(net {pcode} "{pnet}") (pinfunction "{pnum}") (pintype "passive") (uuid "{uid()}"))""")

        all_pads = "\n".join(pads_str)
        w_total = (n_pins - 1) * 2.54
        # Reference em F.Fab para evitar conflito com serigrafia de pinout
        footprints.append(f"""\t(footprint "Connector_PinHeader_2.54mm:PinHeader_1x{n_pins:02d}_P2.54mm_Horizontal"
\t\t(layer "F.Cu") (uuid "{uid()}") (at {xa:.3f} {ya:.3f})
\t\t(property "Reference" "{ref}" (at {w_total/2:.2f} -3.2 0) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1.0 1.0) (thickness 0.15))))
\t\t(property "Value" "{val}" (at {w_total/2:.2f} 3.2 0) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1.0 1.0) (thickness 0.15))))
\t\t(fp_rect (start -1.27 -1.27) (end {w_total+1.27:.2f} 1.27) (stroke (width 0.15) (type solid)) (fill no) (layer "F.Fab") (uuid "{uid()}"))
{all_pads}
\t\t(model "${{KICAD10_3DMODEL_DIR}}/Connector_PinHeader_2.54mm.3dshapes/PinHeader_1x{n_pins:02d}_P2.54mm_Vertical.step"
\t\t\t(offset (xyz 0 0 0))
\t\t\t(scale (xyz 1 1 1))
\t\t\t(rotate (xyz 0 0 -90))
\t\t)
\t)""")

    def add_wire_jumper(ref, val, x1, y1, x2, y2, net_name):
        ncode = net_map.get(net_name, 0)
        x1a = x1 + X_OFF
        y1a = y1 + Y_OFF + Y_SHIFT
        x2a = x2 + X_OFF
        y2a = y2 + Y_OFF + Y_SHIFT
        dx = x2a - x1a
        dy = y2a - y1a
        footprints.append(f"""\t(footprint "OBSAT_Footprints:Wire_Jumper"
\t\t(layer "F.Cu") (uuid "{uid()}") (at {x1a:.3f} {y1a:.3f})
\t\t(property "Reference" "{ref}" (at {dx/2:.2f} -1.8 0) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 0.8 0.8) (thickness 0.12))))
\t\t(property "Value" "{val}" (at {dx/2:.2f} 1.8 0) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 0.8 0.8) (thickness 0.12))))
\t\t(fp_line (start 1.3 0) (end {dx-1.3:.2f} 0) (stroke (width 0.20) (type solid)) (layer "F.SilkS") (uuid "{uid()}"))
\t\t(pad "1" thru_hole circle (at 0 0) (size 1.8 1.8) (drill 0.9) (layers "*.Cu" "*.Mask")
\t\t\t(net {ncode} "{net_name}") (pinfunction "1") (pintype "passive") (uuid "{uid()}"))
\t\t(pad "2" thru_hole circle (at {dx:.3f} {dy:.3f}) (size 1.8 1.8) (drill 0.9) (layers "*.Cu" "*.Mask")
\t\t\t(net {ncode} "{net_name}") (pinfunction "2") (pintype "passive") (uuid "{uid()}"))
\t)""")
        # Trilha em F.Cu para continuidade elétrica no DRC do KiCad
        tracks.append(f"""\t(segment (start {x1a:.3f} {y1a:.3f}) (end {x2a:.3f} {y2a:.3f}) (width 0.60) (layer "F.Cu") (net {ncode}))""")

    def add_silk_label(text, x, y, rot=0, size=0.9):
        xa = x + X_OFF
        ya = y + Y_OFF + Y_SHIFT
        silk_texts.append(f"""\t(gr_text "{text}" (at {xa:.3f} {ya:.3f} {rot}) (layer "F.SilkS") (uuid "{uid()}")
\t\t(effects (font (size {size:.2f} {size:.2f}) (thickness 0.15))))""")

    # 4 Furos de Fixação M3 recuados em 7.0 mm das bordas
    add_mounting_hole("H1", 7.0, 7.0)
    add_mounting_hole("H2", 93.0, 7.0)
    add_mounting_hole("H3", 7.0, 78.0)
    add_mounting_hole("H4", 93.0, 78.0)

    # Componentes de Potência Topo
    add_terminal_block_2p("J1", "Jack P4 / Borne 12V", 18.00, 9.50, rot=180)
    add_terminal_block_2p("SW1", "Chave KCD1", 29.00, 9.50, rot=180)
    add_radial_cap("C1", "470uF / 50V", 30.00, 23.00, rot=0)
    add_lm2596_module("VR1", "Módulo LM2596 (12V->5V)", 63.00, 17.50)
    add_terminal_block_2p("J3", "Potência ESC 12V", 94.50, 20.08, rot=90)

    # ESP32 DevKit V1 (30P) centralizado em x=49.00, y=50.00, rot=90
    add_esp32_devkit_30p("U1", "ESP32 DevKit V1 (30P)", 49.00, 50.00, rot=90)

    # Conectores Horizontais Inferiores (Y=73.00)
    add_pin_header_1x_horizontal("DS1", "Display LCD 16x2 I2C", 11.50, 73.00, 4)
    add_pin_header_1x_horizontal("JOY1", "Joystick VRx,VRy,SW", 31.22, 73.00, 5)
    add_pin_header_1x_horizontal("U2", "GY-291 ADXL345", 51.50, 73.00, 8)
    add_pin_header_1x_horizontal("J2", "Conector Sinal ESC", 80.00, 73.00, 3)

    # JMP3: Wire jumper único em Y=67.50 (500 mils / 12.70 mm pitch standard)
    add_wire_jumper("JMP3", "Wire Jumper +3V3 ADXL", 33.76, 67.50, 46.46, 67.50, "+3V3")

    # Serigrafia informativa
    add_silk_label("12V IN", 15.46, 2.40, size=0.8)
    add_silk_label("GND", 12.92, 4.20, size=0.8)
    add_silk_label("+12V", 18.00, 4.20, size=0.8)

    add_silk_label("CHAVE", 26.46, 2.40, size=0.8)
    add_silk_label("OUT", 23.92, 4.20, size=0.8)
    add_silk_label("IN", 29.00, 4.20, size=0.8)

    add_silk_label("GND", 88.00, 15.00, size=0.8)
    add_silk_label("+12V", 88.00, 20.08, size=0.8)
    add_silk_label("12V ESC", 88.00, 11.00, size=0.8)

    add_silk_label("+", 25.50, 21.50, size=1.0)
    add_silk_label("-", 25.50, 24.50, size=1.0)
    add_silk_label("470uF", 25.50, 27.50, size=0.8)

    add_silk_label("IN+", 42.50, 4.50, size=0.8)
    add_silk_label("IN-", 42.50, 30.50, size=0.8)
    add_silk_label("OUT+", 83.50, 4.50, size=0.8)

    add_silk_label("GND", 11.50, 69.50)
    add_silk_label("5V", 14.04, 69.50)
    add_silk_label("SDA", 16.58, 69.50)
    add_silk_label("SCL", 19.12, 69.50)

    add_silk_label("GND", 31.22, 69.50)
    add_silk_label("3V3", 33.76, 69.50)
    add_silk_label("VRX", 36.30, 69.50)
    add_silk_label("VRY", 38.84, 69.50)
    add_silk_label("SW", 41.38, 69.50)

    add_silk_label("3V3", 51.50, 69.50)
    add_silk_label("GND", 54.04, 69.50)
    add_silk_label("CS", 56.58, 69.50)
    add_silk_label("SDO", 59.12, 69.50)
    add_silk_label("SCL", 61.66, 69.50)
    add_silk_label("SDA", 64.20, 69.50)
    add_silk_label("IT1", 66.74, 69.50)
    add_silk_label("IT2", 69.28, 69.50)

    add_silk_label("PWM", 80.00, 69.50)
    add_silk_label("NC", 82.54, 69.50)
    add_silk_label("GND", 85.08, 69.50)

    # Identificações da ESP32 30P
    add_silk_label("VIN", 66.78, 60.50, size=0.8) # U1:15
    add_silk_label("GND", 64.24, 60.50, size=0.8) # U1:14
    add_silk_label("PWM", 61.70, 60.50, size=0.8) # U1:13 (GPIO13)
    add_silk_label("3V3", 66.78, 39.50, size=0.8) # U1:30
    add_silk_label("SCL", 33.76, 39.50, size=0.8) # U1:17 (GPIO22)
    add_silk_label("SDA", 41.38, 39.50, size=0.8) # U1:20 (GPIO21)

    def raw_track(x1, y1, x2, y2, width, net_name):
        ncode = net_map[net_name]
        x1a = x1 + X_OFF
        y1a = y1 + Y_OFF + Y_SHIFT
        x2a = x2 + X_OFF
        y2a = y2 + Y_OFF + Y_SHIFT
        tracks.append(f"""\t(segment (start {x1a:.3f} {y1a:.3f}) (end {x2a:.3f} {y2a:.3f}) (width {width:.2f}) (layer "B.Cu") (net {ncode}))""")

    def track_miter(x1, y1, x2, y2, width, net_name, miter=1.5, first_axis='Y'):
        dx = x2 - x1
        dy = y2 - y1
        if abs(dx) < 1e-4 or abs(dy) < 1e-4:
            raw_track(x1, y1, x2, y2, width, net_name)
            return

        m = min(miter, abs(dx), abs(dy))
        sx = 1.0 if dx > 0 else -1.0
        sy = 1.0 if dy > 0 else -1.0

        if first_axis == 'Y':
            p_turn1 = (x1, y2 - sy * m)
            p_turn2 = (x1 + sx * m, y2)
        else:
            p_turn1 = (x2 - sx * m, y1)
            p_turn2 = (x2, y1 + sy * m)

        raw_track(x1, y1, p_turn1[0], p_turn1[1], width, net_name)
        raw_track(p_turn1[0], p_turn1[1], p_turn2[0], p_turn2[1], width, net_name)
        raw_track(p_turn2[0], p_turn2[1], x2, y2, width, net_name)

    # ==================== ROTAS DETERMINÍSTICAS EM B.Cu ====================
    # 1. NET: /+12V_RAW (J1:1 em 18.00, 9.50 -> SW1:1 em 29.00, 9.50)
    track_miter(18.00, 9.50, 18.00, 4.50, 1.5, "/+12V_RAW", miter=1.5, first_axis='Y')
    raw_track(18.00, 4.50, 29.00, 4.50, 1.5, "/+12V_RAW")
    track_miter(29.00, 4.50, 29.00, 9.50, 1.5, "/+12V_RAW", miter=1.5, first_axis='Y')

    # 2. NET: /+12V_SWITCHED (SW1:2 -> C1:1, VR1:1 e J3:1)
    track_miter(23.92, 9.50, 23.92, 16.50, 1.5, "/+12V_SWITCHED", miter=1.5, first_axis='Y')
    track_miter(23.92, 16.50, 30.00, 23.00, 1.5, "/+12V_SWITCHED", miter=1.5, first_axis='X')
    raw_track(23.92, 15.00, 36.00, 15.00, 1.5, "/+12V_SWITCHED")
    raw_track(36.00, 15.00, 36.00, 8.25, 1.5, "/+12V_SWITCHED")
    raw_track(36.00, 8.25, 42.50, 8.25, 1.5, "/+12V_SWITCHED")
    raw_track(42.50, 8.25, 42.50, 2.50, 1.5, "/+12V_SWITCHED")
    raw_track(42.50, 2.50, 87.50, 2.50, 1.5, "/+12V_SWITCHED")
    raw_track(87.50, 2.50, 87.50, 20.08, 1.5, "/+12V_SWITCHED")
    raw_track(87.50, 20.08, 94.50, 20.08, 1.5, "/+12V_SWITCHED")

    # 3. NET: +5V (100% B.Cu PLANAR - ZERO JUMPERS)
    # Ramo A: VR1:3 (83.50, 8.25) desce em X=77.00 até U1:15 VIN (66.78, 62.70)
    track_miter(83.50, 8.25, 77.00, 15.00, 0.8, "+5V", miter=1.5, first_axis='Y')
    raw_track(77.00, 15.00, 77.00, 62.70, 0.8, "+5V")
    raw_track(77.00, 62.70, 66.78, 62.70, 0.8, "+5V") # Conexão direta U1:15 VIN

    # Ramo B: De (77.00, 18.00) segue para oeste sob o módulo VR1, contorna C1 e desce direto para DS1:2
    raw_track(77.00, 18.00, 45.60, 18.00, 0.8, "+5V")
    raw_track(45.60, 18.00, 33.60, 30.00, 0.8, "+5V")
    track_miter(33.60, 30.00, 14.04, 73.00, 0.8, "+5V", miter=1.5, first_axis='X')

    # 4. NET: +3V3 (Saída U1:30 em 66.78, 37.30 -> Roteamento elegante sob soquete ESP32 -> JMP3 e ADXL345)
    # Desce de U1:30 para o espaço interno livre sob a ESP32 (Y=48.00), segue para o oeste até X=26.00 e desce para Y=62.70
    raw_track(66.78, 37.30, 66.78, 48.00, 0.8, "+3V3")
    raw_track(66.78, 48.00, 26.00, 48.00, 0.8, "+3V3")
    raw_track(26.00, 48.00, 26.00, 62.70, 0.8, "+3V3")
    track_miter(26.00, 62.70, 33.76, 67.50, 0.8, "+3V3", miter=1.0, first_axis='Y')
    raw_track(33.76, 67.50, 33.76, 73.00, 0.8, "+3V3") # JOY1:2 (+3V3)
    raw_track(46.46, 67.50, 51.50, 67.50, 0.8, "+3V3") # Do Pad 2 de JMP3 para ADXL
    raw_track(51.50, 67.50, 51.50, 73.00, 0.8, "+3V3") # U2:1 (ADXL VCC)
    raw_track(51.50, 67.50, 56.58, 67.50, 0.8, "+3V3")
    track_miter(56.58, 67.50, 56.58, 73.00, 0.8, "+3V3", miter=0.8, first_axis='Y') # U2:3 (ADXL CS)

    # 5. NET: JOYSTICK SIGNALS (Transição limpa a 45° entre U1 e JOY1, folga constante > 1.19mm)
    # JOY_X: U1:4 (38.84, 62.70) -> JOY1:3 (36.30, 73.00)
    raw_track(38.84, 62.70, 38.84, 63.50, 0.6, "/JOY_X")
    raw_track(38.84, 63.50, 36.30, 66.04, 0.6, "/JOY_X")
    raw_track(36.30, 66.04, 36.30, 73.00, 0.6, "/JOY_X")

    # JOY_Y: U1:5 (41.38, 62.70) -> JOY1:4 (38.84, 73.00)
    raw_track(41.38, 62.70, 41.38, 63.50, 0.6, "/JOY_Y")
    raw_track(41.38, 63.50, 38.84, 66.04, 0.6, "/JOY_Y")
    raw_track(38.84, 66.04, 38.84, 73.00, 0.6, "/JOY_Y")

    # JOY_SW: U1:6 (43.92, 62.70) -> JOY1:5 (41.38, 73.00)
    raw_track(43.92, 62.70, 43.92, 63.50, 0.6, "/JOY_SW")
    raw_track(43.92, 63.50, 41.38, 66.04, 0.6, "/JOY_SW")
    raw_track(41.38, 66.04, 41.38, 73.00, 0.6, "/JOY_SW")

    # 6. NET: /PWM_ESC (U1:13 GPIO13 em 61.70, 62.70 -> J2:1 em 80.00, 73.00 - ZERO JUMPERS)
    raw_track(61.70, 62.70, 61.70, 69.80, 0.6, "/PWM_ESC")
    raw_track(61.70, 69.80, 80.00, 69.80, 0.6, "/PWM_ESC")
    raw_track(80.00, 69.80, 80.00, 73.00, 0.6, "/PWM_ESC")

    # 7. NET: /I2C_SDA (U1:20 em 41.38, 37.30 -> DS1:3 em 16.58, 73.00 e U2:6 em 64.20, 73.00)
    track_miter(41.38, 37.30, 41.38, 32.30, 0.6, "/I2C_SDA", miter=1.5, first_axis='Y')
    track_miter(41.38, 32.30, 16.58, 73.00, 0.6, "/I2C_SDA", miter=1.5, first_axis='X')
    track_miter(16.58, 73.00, 16.58, 79.50, 0.6, "/I2C_SDA", miter=1.0, first_axis='Y')
    raw_track(16.58, 79.50, 64.20, 79.50, 0.6, "/I2C_SDA")
    track_miter(64.20, 79.50, 64.20, 73.00, 0.6, "/I2C_SDA", miter=1.0, first_axis='Y')

    # 8. NET: /I2C_SCL (U1:17 em 33.76, 37.30 -> DS1:4 em 19.12, 73.00 e U2:5 em 61.66, 73.00)
    track_miter(33.76, 37.30, 33.76, 34.50, 0.6, "/I2C_SCL", miter=1.5, first_axis='Y')
    track_miter(33.76, 34.50, 19.12, 73.00, 0.6, "/I2C_SCL", miter=1.5, first_axis='X')
    track_miter(19.12, 73.00, 19.12, 77.00, 0.6, "/I2C_SCL", miter=1.0, first_axis='Y')
    raw_track(19.12, 77.00, 61.66, 77.00, 0.6, "/I2C_SCL")
    track_miter(61.66, 77.00, 61.66, 73.00, 0.6, "/I2C_SCL", miter=1.0, first_axis='Y')

    # 9. STUBS TÉRMICOS DE GND PARA A ZONA B.Cu
    raw_track(12.92, 9.50, 12.92, 13.50, 1.0, "GND") # J1:2
    raw_track(35.00, 23.00, 35.00, 18.50, 1.0, "GND") # C1:2 (-)
    raw_track(42.50, 26.75, 42.50, 30.00, 1.0, "GND") # VR1:2 IN-
    raw_track(83.50, 26.75, 83.50, 30.00, 1.0, "GND") # VR1:4 OUT-
    raw_track(94.50, 15.00, 97.50, 15.00, 1.0, "GND") # J3:2
    raw_track(64.24, 37.30, 64.24, 40.50, 0.8, "GND") # U1:29
    raw_track(64.24, 62.70, 64.24, 59.00, 0.8, "GND") # U1:14
    raw_track(11.50, 73.00, 9.00, 73.00, 0.8, "GND") # DS1:1
    raw_track(31.22, 73.00, 28.50, 73.00, 0.8, "GND") # JOY1:1
    raw_track(54.04, 73.00, 54.04, 69.50, 0.8, "GND") # U2:2 (ADXL GND)
    raw_track(59.12, 73.00, 59.12, 69.50, 0.8, "GND") # U2:4 (ADXL SDO -> GND)
    raw_track(85.08, 73.00, 88.00, 73.00, 0.8, "GND") # J2:3

    nets_str = "\n".join([f'\t(net {i} "{name}")' for i, name in enumerate(net_names)])
    fps_str = "\n".join(footprints)
    tracks_str = "\n".join(tracks)
    silk_str = "\n".join(silk_texts)

    # Coordenadas absolutas de Edge.Cuts e Zone B.Cu (Placa 100x85 mm)
    x0, y0 = X_OFF, Y_OFF
    x1, y1 = X_OFF + 100.0, Y_OFF + 85.0

    zone_bcu = f"""\t(zone (net {net_map['GND']}) (net_name "GND") (layer "B.Cu") (uuid "{uid()}")
\t\t(hatch edge 0.5)
\t\t(connect_pads (clearance 0.40))
\t\t(min_thickness 0.25)
\t\t(filled_areas_thickness no)
\t\t(fill (thermal_gap 0.40) (thermal_bridge_width 0.50))
\t\t(polygon
\t\t\t(pts
\t\t\t\t(xy {x0 - 0.5:.2f} {y0 - 0.5:.2f})
\t\t\t\t(xy {x1 + 0.5:.2f} {y0 - 0.5:.2f})
\t\t\t\t(xy {x1 + 0.5:.2f} {y1 + 0.5:.2f})
\t\t\t\t(xy {x0 - 0.5:.2f} {y1 + 0.5:.2f})
\t\t\t)
\t\t)
\t)"""

    pcb_content = f"""(kicad_pcb
\t(version 20260206)
\t(generator "pcbnew")
\t(generator_version "10.0")
\t(general
\t\t(thickness 1.6)
\t\t(legacy_teardrops no)
\t)
\t(paper "A4")
\t(title_block
\t\t(title "Bancada de Ensaios Vibratórios OBSAT - ESP32 30P Face Simples")
\t\t(date "2026-11-16")
\t\t(rev "v2.0-30P")
\t\t(company "IFSC / Ad Astra - OBSAT")
\t\t(comment 1 "Placa Face Simples 100x85mm (LPKF B.Cu) com 1 Wire Jumper e LM2596/ESP32 30P 3D")
\t\t(comment 2 "Roteamento determinístico: 1.5mm (12V), 0.8mm (5V/3V3), 0.6mm (Sinais), Clearance 0.40mm")
\t)
\t(layers
\t\t(0 "F.Cu" signal)
\t\t(2 "B.Cu" signal)
\t\t(5 "F.SilkS" user "F.Silkscreen")
\t\t(7 "B.SilkS" user "B.Silkscreen")
\t\t(1 "F.Mask" user)
\t\t(3 "B.Mask" user)
\t\t(25 "Edge.Cuts" user)
\t\t(27 "Margin" user)
\t\t(31 "F.CrtYd" user "F.Courtyard")
\t\t(29 "B.CrtYd" user "B.Courtyard")
\t)
\t(setup
\t\t(pad_to_mask_clearance 0.05)
\t\t(allow_soldermask_bridges_in_footprints no)
\t\t(tenting
\t\t\t(front yes)
\t\t\t(back yes)
\t\t)
\t\t(covering
\t\t\t(front no)
\t\t\t(back no)
\t\t)
\t\t(plugging
\t\t\t(front no)
\t\t\t(back no)
\t\t)
\t\t(capping no)
\t\t(filling no)
\t\t(pcbplotparams
\t\t\t(layerselection 0x00000000_00000000_55555555_5755f5ff)
\t\t\t(plot_on_all_layers_selection 0x00000000_00000000_00000000_00000000)
\t\t\t(disableapertmacros no)
\t\t\t(usegerberextensions yes)
\t\t\t(usegerberattributes yes)
\t\t\t(usegerberadvancedattributes yes)
\t\t\t(creategerberjobfile yes)
\t\t\t(dashed_line_dash_ratio 12.000000)
\t\t\t(dashed_line_gap_ratio 3.000000)
\t\t\t(svgprecision 4)
\t\t\t(plotframeref no)
\t\t\t(viasonmask no)
\t\t\t(mode 1)
\t\t\t(useauxorigin no)
\t\t\t(hpglpennumber 1)
\t\t\t(hpglpenspeed 20)
\t\t\t(hpglpendiameter 15.000000)
\t\t\t(pdf_front_fp_property_popups yes)
\t\t\t(pdf_back_fp_property_popups yes)
\t\t\t(dxfpolygonmode yes)
\t\t\t(dxfimperialunits no)
\t\t\t(dxfusepcbnewfont no)
\t\t\t(psnegative no)
\t\t\t(psa4output no)
\t\t\t(plotreference yes)
\t\t\t(plotvalue yes)
\t\t\t(plotfptext yes)
\t\t\t(plotinvisibletext no)
\t\t\t(sketchpadsonfab no)
\t\t\t(subtractmaskfromsilk no)
\t\t\t(outputformat 1)
\t\t\t(mirror no)
\t\t\t(drillshape 1)
\t\t\t(scaleselection 1)
\t\t\t(outputdirectory "gerber/")
\t\t)
\t)
{nets_str}
\t(gr_line (start {x0:.2f} {y0:.2f}) (end {x1:.2f} {y0:.2f}) (stroke (width 0.15) (type solid)) (layer "Edge.Cuts") (uuid "{uid()}"))
\t(gr_line (start {x1:.2f} {y0:.2f}) (end {x1:.2f} {y1:.2f}) (stroke (width 0.15) (type solid)) (layer "Edge.Cuts") (uuid "{uid()}"))
\t(gr_line (start {x1:.2f} {y1:.2f}) (end {x0:.2f} {y1:.2f}) (stroke (width 0.15) (type solid)) (layer "Edge.Cuts") (uuid "{uid()}"))
\t(gr_line (start {x0:.2f} {y1:.2f}) (end {x0:.2f} {y0:.2f}) (stroke (width 0.15) (type solid)) (layer "Edge.Cuts") (uuid "{uid()}"))

{fps_str}
{tracks_str}
{silk_str}
{zone_bcu}
)
"""

    with open(PCB_PATH, "w", encoding="utf-8") as f:
        f.write(pcb_content)
    print(f"[OK] Arquivo PCB gerado com sucesso em: {PCB_PATH}")

if __name__ == "__main__":
    generate_pcb()
