"""
Gerador determinístico do arquivo PCB (.kicad_pcb) para a Placa 08 - Opção A (80.0 x 75.0 mm):
- Arquitetura Retangular Compacta (80x75mm):
  * Borda Norte: J1 (12V IN) e SW1 (Chave KCD1) lado a lado, aberturas voltadas para o Norte (fora)
  * Superior Esquerda: C1 (470uF) com folga >= 6mm da ESP32
  * Superior Centro/Direita: VR1 (LM2596) com >= 4.5mm de folga até SW1 + J3 (12V ESC, abertura Leste) + J2 (PWM ESC)
  * Centro: U1 (ESP32 30P Horizontal) com modelo 3D alinhado nos soquetes
  * Borda Frontal Sul: JOY1 (Joystick), U2 (ADXL345), DS1 (LCD 16x2 I2C)
- Face Simples 100% em B.Cu (Usinagem CNC LPKF)
- ZERO Jumpers de fio / ZERO Rebites condutivos
- Larguras: 1.50mm (12V), 0.80mm (5V/3V3), 0.60mm (Sinais/I2C) | Clearance >= 0.40mm
"""

import os
import re
import uuid

PROJECT_DIR = os.path.dirname(os.path.abspath(__file__))
PROJECT_NAME = "08_esc_lcd_adxl345_buck_buttons_single_v2_30p_s"
NET_PATH = os.path.join(PROJECT_DIR, f"{PROJECT_NAME}.net")
PCB_PATH = os.path.join(PROJECT_DIR, f"{PROJECT_NAME}.kicad_pcb")

STEP_ESP32 = "${KIPRJMOD}/3d_models/ESP-32.STEP"
STEP_LM2596 = "${KIPRJMOD}/3d_models/LM2596.step"

X_OFF = 100.0
Y_OFF = 50.0

def uid():
    return str(uuid.uuid4())

def parse_netlist(netlist_file):
    pin_nets = {}
    net_names = [""]
    net_map = {"": 0}

    with open(netlist_file, 'r', encoding='utf-8') as f:
        content = f.read()

    nets = re.findall(r'\(net\s+\(code\s+"?(\d+)"?\)\s+\(name\s+"([^"]+)"\)([\s\S]*?)(?=\(net|\)$)', content)
    for code_str, net_name, nodes_block in nets:
        net_names.append(net_name)
        net_code = len(net_names) - 1
        net_map[net_name] = net_code
        nodes = re.findall(r'\(node\s+\(ref\s+"([^"]+)"\)\s+\(pin\s+"([^"]+)"\)', nodes_block)
        for ref, pin in nodes:
            pin_nets[(ref, pin)] = net_name

    return pin_nets, net_names, net_map

def build():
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
        ya = y + Y_OFF
        p1_net = pin_nets.get((ref, "1"), "")
        p2_net = pin_nets.get((ref, "2"), "")
        c1 = net_map.get(p1_net, 0)
        c2 = net_map.get(p2_net, 0)
        footprints.append(f"""\t(footprint "TerminalBlock_Phoenix:TerminalBlock_Phoenix_MKDS-1,5-2-5.08_1x02_P5.08mm_Horizontal"
\t\t(layer "F.Cu") (uuid "{uid()}") (at {xa:.3f} {ya:.3f} {rot})
\t\t(property "Reference" "{ref}" (at 2.54 -5.5 {rot}) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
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

    def add_radial_cap(ref, val, x, y, rot=270):
        xa = x + X_OFF
        ya = y + Y_OFF
        p1_net = pin_nets.get((ref, "1"), "")
        p2_net = pin_nets.get((ref, "2"), "")
        c1 = net_map.get(p1_net, 0)
        c2 = net_map.get(p2_net, 0)
        footprints.append(f"""\t(footprint "Capacitor_THT:CP_Radial_D12.5mm_P5.00mm"
\t\t(layer "F.Cu") (uuid "{uid()}") (at {xa:.3f} {ya:.3f} {rot})
\t\t(property "Reference" "{ref}" (at 2.5 -7.5 {rot}) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(property "Value" "{val}" (at 2.5 7.5 {rot}) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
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
        ya = y + Y_OFF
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
\t\t(property "Reference" "{ref}" (at 0 -13 0) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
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
        ya = y + Y_OFF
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
\t\t(property "Reference" "{ref}" (at 0 -22.0 {rot}) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1.2 1.2) (thickness 0.15))))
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

    def add_pin_header_1x_horizontal(ref, val, x, y, n_pins, rot=0):
        xa = x + X_OFF
        ya = y + Y_OFF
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
        footprints.append(f"""\t(footprint "Connector_PinHeader_2.54mm:PinHeader_1x{n_pins:02d}_P2.54mm_Horizontal"
\t\t(layer "F.Cu") (uuid "{uid()}") (at {xa:.3f} {ya:.3f} {rot})
\t\t(property "Reference" "{ref}" (at {w_total/2:.2f} -3.2 {rot}) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1.0 1.0) (thickness 0.15))))
\t\t(property "Value" "{val}" (at {w_total/2:.2f} 3.2 {rot}) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1.0 1.0) (thickness 0.15))))
\t\t(fp_rect (start -1.27 -1.27) (end {w_total+1.27:.2f} 1.27) (stroke (width 0.15) (type solid)) (fill no) (layer "F.Fab") (uuid "{uid()}"))
{all_pads}
\t\t(model "${{KICAD10_3DMODEL_DIR}}/Connector_PinHeader_2.54mm.3dshapes/PinHeader_1x{n_pins:02d}_P2.54mm_Vertical.step"
\t\t\t(offset (xyz 0 0 0))
\t\t\t(scale (xyz 1 1 1))
\t\t\t(rotate (xyz 0 0 -90))
\t\t)
\t)""")

    def add_silk_label(text, x, y, rot=0, size=0.8):
        xa = x + X_OFF
        ya = y + Y_OFF
        silk_texts.append(f"""\t(gr_text "{text}" (at {xa:.3f} {ya:.3f} {rot}) (layer "F.SilkS") (uuid "{uid()}")
\t\t(effects (font (size {size:.2f} {size:.2f}) (thickness 0.15))))""")

    # 4 Furos M3 recuados em 5.5 mm das bordas da placa 80x75 mm
    add_mounting_hole("H1", 5.5, 5.5)
    add_mounting_hole("H2", 74.5, 5.5)
    add_mounting_hole("H3", 5.5, 69.5)
    add_mounting_hole("H4", 74.5, 69.5)

    # Borda Norte: J1 e SW1 lado a lado (rot=180 -> abertura para Norte/fora!)
    add_terminal_block_2p("J1", "Jack P4 / Borne 12V", 17.00, 6.00, rot=180)
    add_terminal_block_2p("SW1", "Chave KCD1", 30.50, 6.00, rot=180)

    # C1: 470uF em (14.00, 21.00) rot=270 -> P1(+) em (14.00, 21.00), P2(-) em (14.00, 26.00)
    add_radial_cap("C1", "470uF / 50V", 14.00, 21.00, rot=270)

    # VR1: LM2596 em (46.00, 25.50) -> 4.5mm de folga até SW1!
    # IN+(25.50, 16.25), IN-(25.50, 34.75), OUT+(66.50, 16.25), OUT-(66.50, 34.75)
    add_lm2596_module("VR1", "Módulo LM2596 (12V->5V)", 46.00, 25.50)

    # J3: MKDS 2P em (74.50, 22.00) rot=90 (abertura para Leste/fora!) -> P1(+12V_SWITCHED) em (74.50, 22.00), P2(GND) em (74.50, 16.92)
    add_terminal_block_2p("J3", "Potência ESC 12V", 74.50, 22.00, rot=90)

    # J2: PinHeader 1x03 em (74.50, 41.50) rot=90 -> P1(PWM) em (74.50, 41.50), P2(NC) em (74.50, 38.96), P3(GND) em (74.50, 36.42)
    add_pin_header_1x_horizontal("J2", "Conector Sinal ESC", 74.50, 41.50, 3, rot=90)

    # ESP32 DevKit V1 30P centralizada em (38.00, 52.00) rot=90
    # Fileira Norte Y=39.30, Fileira Sul Y=64.70
    add_esp32_devkit_30p("U1", "ESP32 DevKit V1 (30P)", 38.00, 52.00, rot=90)

    # Conectores Frontais em Y=69.50:
    add_pin_header_1x_horizontal("JOY1", "Joystick VRx,VRy,SW", 22.76, 69.50, 5, rot=0)
    add_pin_header_1x_horizontal("U2", "GY-291 ADXL345", 36.00, 69.50, 8, rot=0)
    add_pin_header_1x_horizontal("DS1", "Display LCD 16x2 I2C", 64.62, 69.50, 4, rot=180)

    # Silkscreen Labels
    add_silk_label("12V", 17.00, 2.20, size=0.8)
    add_silk_label("GND", 11.92, 2.20, size=0.8)
    add_silk_label("SW_IN", 30.50, 2.20, size=0.8)
    add_silk_label("SW_OUT", 25.42, 2.20, size=0.8)
    add_silk_label("+12V", 69.50, 22.00, size=0.8)
    add_silk_label("GND", 69.50, 16.92, size=0.8)
    add_silk_label("PWM", 70.00, 41.50, size=0.8)
    add_silk_label("GND", 70.00, 36.42, size=0.8)

    add_silk_label("GND", 22.76, 73.30, size=0.8)
    add_silk_label("3V3", 25.30, 73.30, size=0.8)
    add_silk_label("VRX", 27.84, 73.30, size=0.8)
    add_silk_label("VRY", 30.38, 73.30, size=0.8)
    add_silk_label("SW", 32.92, 73.30, size=0.8)

    add_silk_label("3V3", 36.00, 73.30, size=0.8)
    add_silk_label("GND", 38.54, 73.30, size=0.8)
    add_silk_label("CS", 41.08, 73.30, size=0.8)
    add_silk_label("SDO", 43.62, 73.30, size=0.8)
    add_silk_label("SCL", 46.16, 73.30, size=0.8)
    add_silk_label("SDA", 48.70, 73.30, size=0.8)

    add_silk_label("SCL", 57.00, 73.30, size=0.8)
    add_silk_label("SDA", 59.54, 73.30, size=0.8)
    add_silk_label("5V", 62.08, 73.30, size=0.8)
    add_silk_label("GND", 64.62, 73.30, size=0.8)

    def raw_track(x1, y1, x2, y2, width, net_name):
        ncode = net_map[net_name]
        x1a = x1 + X_OFF
        y1a = y1 + Y_OFF
        x2a = x2 + X_OFF
        y2a = y2 + Y_OFF
        tracks.append(f"""\t(segment (start {x1a:.3f} {y1a:.3f}) (end {x2a:.3f} {y2a:.3f}) (width {width:.2f}) (layer "B.Cu") (net {ncode}))""")

    # ==================== ROTAS DETERMINÍSTICAS (B.Cu) ====================
    # 1. NET: /+12V_RAW (J1:1 em 17.00, 6.00 -> contorno Norte Y=2.80 -> SW1:1 em 30.50, 6.00)
    raw_track(17.00, 6.00, 17.00, 2.80, 1.5, "/+12V_RAW")
    raw_track(17.00, 2.80, 30.50, 2.80, 1.5, "/+12V_RAW")
    raw_track(30.50, 2.80, 30.50, 6.00, 1.5, "/+12V_RAW")

    # 2. NET: /+12V_SWITCHED (SW1:2 em 25.42, 6.00 -> VR1:1 em 25.50, 16.25 -> C1:1 em 14.00, 21.00 -> J3:1 em 74.50, 22.00)
    raw_track(25.42, 6.00, 25.42, 10.50, 1.5, "/+12V_SWITCHED")
    raw_track(25.42, 10.50, 25.50, 16.25, 1.5, "/+12V_SWITCHED") # VR1:1 (IN+)
    raw_track(25.42, 10.50, 20.50, 10.50, 1.5, "/+12V_SWITCHED")
    raw_track(20.50, 10.50, 20.50, 21.00, 1.5, "/+12V_SWITCHED")
    raw_track(20.50, 21.00, 14.00, 21.00, 1.5, "/+12V_SWITCHED") # C1:1 (+)
    raw_track(25.42, 10.50, 70.00, 10.50, 1.5, "/+12V_SWITCHED")
    raw_track(70.00, 10.50, 70.00, 22.00, 1.5, "/+12V_SWITCHED")
    raw_track(70.00, 22.00, 74.50, 22.00, 1.5, "/+12V_SWITCHED") # J3:1 (+12V ESC)

    # 3. NET: +5V (VR1:3 em 66.50, 16.25 -> sul até Y=31.00 -> Leste X=78.00 -> Y=61.50 -> U1:15 e DS1:2)
    raw_track(66.50, 16.25, 66.50, 31.00, 0.8, "+5V")
    raw_track(66.50, 31.00, 78.00, 31.00, 0.8, "+5V")
    raw_track(78.00, 31.00, 78.00, 61.50, 0.8, "+5V")
    raw_track(78.00, 61.50, 55.78, 61.50, 0.8, "+5V")
    raw_track(55.78, 61.50, 55.78, 64.70, 0.8, "+5V") # U1:15 (+5V)
    raw_track(62.08, 61.50, 62.08, 69.50, 0.8, "+5V") # DS1:2 (+5V)

    # 4. NET: /PWM_ESC (U1:13 em 50.70, 64.70 -> J2:1 em 74.50, 41.50)
    raw_track(50.70, 64.70, 50.70, 56.50, 0.6, "/PWM_ESC")
    raw_track(50.70, 56.50, 71.50, 56.50, 0.6, "/PWM_ESC")
    raw_track(71.50, 56.50, 71.50, 41.50, 0.6, "/PWM_ESC")
    raw_track(71.50, 41.50, 74.50, 41.50, 0.6, "/PWM_ESC")

    # 5. NET: +3V3 (U1:30 em 55.78, 39.30 -> canal interno Y=45.50 -> lateral oeste externa X=13.00 -> Y=72.50 -> JOY1:2 e U2:1)
    raw_track(55.78, 39.30, 55.78, 45.50, 0.8, "+3V3")
    raw_track(55.78, 45.50, 20.00, 45.50, 0.8, "+3V3")
    raw_track(20.00, 45.50, 20.00, 47.50, 0.8, "+3V3")
    raw_track(20.00, 47.50, 13.00, 47.50, 0.8, "+3V3")
    raw_track(13.00, 47.50, 13.00, 72.50, 0.8, "+3V3")
    raw_track(13.00, 72.50, 36.00, 72.50, 0.8, "+3V3")
    raw_track(25.30, 72.50, 25.30, 69.50, 0.8, "+3V3") # JOY1:2 (+3V3)
    raw_track(36.00, 72.50, 36.00, 69.50, 0.8, "+3V3") # U2:1 (+3V3)

    # 6. NET: JOYSTICK SIGNALS
    raw_track(27.84, 64.70, 27.84, 69.50, 0.6, "/JOY_X")
    raw_track(30.38, 64.70, 30.38, 69.50, 0.6, "/JOY_Y")
    raw_track(32.92, 64.70, 32.92, 69.50, 0.6, "/JOY_SW")

    # 7. NETS: I2C BUS
    raw_track(38.00, 64.70, 38.00, 67.80, 0.6, "/I2C_SCL")
    raw_track(38.00, 67.80, 57.00, 67.80, 0.6, "/I2C_SCL")
    raw_track(46.16, 67.80, 46.16, 69.50, 0.6, "/I2C_SCL") # U2:5
    raw_track(57.00, 67.80, 57.00, 69.50, 0.6, "/I2C_SCL") # DS1:4

    raw_track(40.54, 64.70, 40.54, 66.40, 0.6, "/I2C_SDA")
    raw_track(40.54, 66.40, 59.54, 66.40, 0.6, "/I2C_SDA")
    raw_track(59.54, 66.40, 59.54, 69.50, 0.6, "/I2C_SDA") # DS1:3
    raw_track(59.54, 69.50, 59.54, 71.20, 0.6, "/I2C_SDA")
    raw_track(59.54, 71.20, 48.70, 71.20, 0.6, "/I2C_SDA")
    raw_track(48.70, 71.20, 48.70, 69.50, 0.6, "/I2C_SDA") # U2:6

    # 8. NET: GND
    raw_track(11.92, 6.00, 9.00, 6.00, 1.0, "GND") # J1:2
    raw_track(14.00, 26.00, 10.00, 26.00, 1.0, "GND") # C1:2 (-)
    raw_track(25.50, 34.75, 25.50, 31.00, 1.0, "GND") # VR1:2 IN-
    raw_track(66.50, 34.75, 66.50, 38.00, 1.0, "GND") # VR1:4 OUT-
    raw_track(74.50, 16.92, 74.50, 13.00, 1.0, "GND") # J3:2
    raw_track(74.50, 36.42, 77.00, 36.42, 0.8, "GND") # J2:3
    raw_track(53.24, 39.30, 53.24, 42.00, 0.8, "GND") # U1:29
    raw_track(53.24, 64.70, 53.24, 59.50, 0.8, "GND") # U1:14
    raw_track(22.76, 69.50, 16.00, 69.50, 0.8, "GND") # JOY1:1
    raw_track(16.00, 69.50, 16.00, 58.00, 0.8, "GND")
    raw_track(38.54, 69.50, 38.54, 73.60, 0.8, "GND") # U2:2
    raw_track(43.62, 69.50, 43.62, 73.60, 0.8, "GND") # U2:4
    raw_track(64.62, 69.50, 64.62, 73.60, 0.8, "GND") # DS1:1
    raw_track(38.54, 73.60, 67.00, 73.60, 0.8, "GND") # Highway Leste

    nets_str = "\n".join([f'\t(net {i} "{name}")' for i, name in enumerate(net_names)])
    fps_str = "\n".join(footprints)
    tracks_str = "\n".join(tracks)
    silk_str = "\n".join(silk_texts)

    # Coordenadas de Edge.Cuts e Zone B.Cu (Placa 80x75 mm)
    x0, y0 = X_OFF, Y_OFF
    x1, y1 = X_OFF + 80.0, Y_OFF + 75.0

    zone_bcu = f"""\t(zone (net {net_map['GND']}) (net_name "GND") (layer "B.Cu") (uuid "{uid()}")
\t\t(hatch edge 0.5)
\t\t(connect_pads (clearance 0.40))
\t\t(min_thickness 0.25)
\t\t(filled_areas_thickness no)
\t\t(fill yes (thermal_gap 0.40) (thermal_bridge_width 0.50) (island_removal_mode 0))
\t\t(polygon
\t\t\t(pts
\t\t\t\t(xy {x0 - 0.5:.2f} {y0 - 0.5:.2f})
\t\t\t\t(xy {x1 + 0.5:.2f} {y0 - 0.5:.2f})
\t\t\t\t(xy {x1 + 0.5:.2f} {y1 + 0.5:.2f})
\t\t\t\t(xy {x0 - 0.5:.2f} {y1 + 0.5:.2f})
\t\t\t\t(xy {x0 - 0.5:.2f} {y0 - 0.5:.2f})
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
\t\t(title "Bancada de Ensaios Vibratórios OBSAT v6.0 - Opção A (80x75mm)")
\t\t(date "2026-11-18")
\t\t(rev "v3.2-30P-OptA")
\t\t(company "IFSC / Ad Astra - OBSAT")
\t\t(comment 1 "Placa Face Simples 80x75mm (LPKF B.Cu) com ZERO Jumpers e ZERO Rebites")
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
\t\t\t(svguseinch no)
\t\t\t(svgprecision 6)
\t\t\t(excludeedgelayer yes)
\t\t\t(plotframeref no)
\t\t\t(viasonmask no)
\t\t\t(mode 1)
\t\t\t(useauxorigin no)
\t\t\t(hpglpennumber 1)
\t\t\t(hpglpenspeed 20)
\t\t\t(hpglpendiameter 15.000000)
\t\t\t(pdf_front_fp_property_popups yes)
\t\t\t(pdf_back_fp_property_popups yes)
\t\t\t(dxfpadmode 0)
\t\t\t(dxfsmimode 0)
\t\t\t(dxfpadfill 0)
\t\t\t(formats 1)
\t\t)
\t)
{nets_str}
\t(gr_rect (start {x0:.2f} {y0:.2f}) (end {x1:.2f} {y1:.2f}) (stroke (width 0.15) (type solid)) (fill no) (layer "Edge.Cuts") (uuid "{uid()}"))
{fps_str}
{tracks_str}
{zone_bcu}
{silk_str}
)"""

    with open(PCB_PATH, 'w', encoding='utf-8') as f:
        f.write(pcb_content)

    print(f"[OK] Arquivo PCB gerado com sucesso em: {PCB_PATH}")

if __name__ == "__main__":
    build()
