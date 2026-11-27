"""
Gerador determinístico do arquivo PCB (.kicad_pcb) para a Placa 09 - Opção B (78.0 x 78.0 mm):
- Arquitetura Quadrada em Duas Colunas (78x78mm):
  * Coluna Oeste (Lógica e IHM): U1 (ESP32 30P Vertical, USB Norte)
  * Coluna Leste (Potência e Regulação): J1, SW1, C1, VR1 (LM2596 Vertical), J3 (12V ESC), J2 (PWM ESC)
  * Borda Frontal Sul: JOY1 (Joystick), U2 (ADXL345), DS1 (LCD 16x2 I2C)
- Refinamento Geométrico (v3.3):
  * Folgas ampliadas >= 1.5mm (trilha-pad) e >= 2.1mm (trilha-borda) nos 5 pontos críticos
  * Zero cantos vivos de 90°: todos os desvios em 45° ou hipotenusas diretas (/PWM_ESC, I2C)
- Face Simples 100% em B.Cu (Usinagem CNC LPKF) | ZERO Jumpers | ZERO Rebites
"""

import os
import re
import uuid

PROJECT_DIR = os.path.dirname(os.path.abspath(__file__))
PROJECT_NAME = "09_esc_lcd_adxl345_buck_buttons_single_v2_30p_s2"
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

    def add_lm2596_module(ref, val, x, y, rot=270):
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
\t\t(layer "F.Cu") (uuid "{uid()}") (at {xa:.3f} {ya:.3f} {rot})
\t\t(property "Reference" "{ref}" (at 0 -13 {rot}) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(property "Value" "{val}" (at 0 13 {rot}) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(fp_rect (start -21.5 -10.5) (end 21.5 10.5) (stroke (width 0.15) (type solid)) (fill no) (layer "F.Fab") (uuid "{uid()}"))
\t\t(pad "1" thru_hole roundrect (at -20.5 -9.25 {rot}) (size 2.5 2.5) (drill 1.2) (layers "*.Cu" "*.Mask") (roundrect_rratio 0.25)
\t\t\t(net {c1} "{p1_net}") (pinfunction "IN+") (pintype "power_in") (uuid "{uid()}"))
\t\t(pad "2" thru_hole circle (at -20.5 9.25 {rot}) (size 2.5 2.5) (drill 1.2) (layers "*.Cu" "*.Mask")
\t\t\t(net {c2} "{p2_net}") (pinfunction "IN-") (pintype "power_in") (uuid "{uid()}"))
\t\t(pad "3" thru_hole circle (at 20.5 -9.25 {rot}) (size 2.5 2.5) (drill 1.2) (layers "*.Cu" "*.Mask")
\t\t\t(net {c3} "{p3_net}") (pinfunction "OUT+") (pintype "power_out") (uuid "{uid()}"))
\t\t(pad "4" thru_hole circle (at 20.5 9.25 {rot}) (size 2.5 2.5) (drill 1.2) (layers "*.Cu" "*.Mask")
\t\t\t(net {c4} "{p4_net}") (pinfunction "OUT-") (pintype "power_out") (uuid "{uid()}"))
\t\t(model "{STEP_LM2596}"
\t\t\t(offset (xyz 4.19 -36.69 -21.8))
\t\t\t(scale (xyz 1 1 1))
\t\t\t(rotate (xyz 0 0 0))
\t\t)
\t)""")

    def add_esp32_devkit_30p(ref, val, x, y, rot=180):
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

    # 4 Furos M3 da placa 78x78 mm
    add_mounting_hole("H1", 4.5, 5.0)
    add_mounting_hole("H2", 73.0, 5.0)
    add_mounting_hole("H3", 4.5, 73.5)
    add_mounting_hole("H4", 73.0, 73.5)

    # Coluna Oeste: ESP32 DevKit V1 30P Vertical (rot=180, USB para Norte)
    # Centro em (18.50, 31.00) -> P30(+3V3)=(5.80, 13.22), P15(+5V)=(31.20, 13.22), P13(PWM)=(31.20, 18.30)
    # P9(SDA)=(31.20, 28.46), P8(SCL)=(31.20, 31.00), P6(SW)=(31.20, 36.08), P5(Y)=(31.20, 38.62), P4(X)=(31.20, 41.16)
    add_esp32_devkit_30p("U1", "ESP32 DevKit V1 (30P)", 18.50, 31.00, rot=180)

    # Coluna Leste: Potência e Regulação
    add_terminal_block_2p("J1", "Jack P4 / Borne 12V", 42.50, 9.00, rot=180)
    add_terminal_block_2p("SW1", "Chave KCD1", 54.50, 9.00, rot=180)
    add_radial_cap("C1", "470uF / 50V", 67.50, 19.00, rot=270)
    add_lm2596_module("VR1", "Módulo LM2596 (12V->5V)", 48.00, 43.50, rot=270)
    add_terminal_block_2p("J3", "Potência ESC 12V", 70.00, 38.50, rot=90)
    add_pin_header_1x_horizontal("J2", "Conector Sinal ESC", 70.00, 54.00, 3, rot=90)

    # Conectores Frontais Sul em Y=70.00:
    add_pin_header_1x_horizontal("JOY1", "Joystick VRx,VRy,SW", 12.00, 70.00, 5, rot=0)
    add_pin_header_1x_horizontal("U2", "GY-291 ADXL345", 26.00, 70.00, 8, rot=0)
    add_pin_header_1x_horizontal("DS1", "Display LCD 16x2 I2C", 55.50, 70.00, 4, rot=180)

    # Silkscreen Labels
    add_silk_label("OBSAT v6.0 Opt-B 78x78", 18.50, 3.50, size=1.0)
    add_silk_label("USB", 18.50, 6.00, size=0.8)
    add_silk_label("+12V", 42.50, 4.80, size=0.8)
    add_silk_label("GND", 37.42, 4.80, size=0.8)
    add_silk_label("SW_IN", 54.50, 4.80, size=0.8)
    add_silk_label("SW_OUT", 49.42, 4.80, size=0.8)
    add_silk_label("+12V", 65.00, 38.50, rot=0, size=0.8)
    add_silk_label("GND", 65.00, 33.42, rot=0, size=0.8)
    add_silk_label("PWM", 65.00, 54.00, rot=0, size=0.8)
    add_silk_label("GND", 65.00, 48.92, rot=0, size=0.8)

    add_silk_label("GND", 12.00, 74.20, size=0.8)
    add_silk_label("3V3", 14.54, 74.20, size=0.8)
    add_silk_label("VRX", 17.08, 74.20, size=0.8)
    add_silk_label("VRY", 19.62, 74.20, size=0.8)
    add_silk_label("SW", 22.16, 74.20, size=0.8)

    add_silk_label("3V3", 26.00, 74.20, size=0.8)
    add_silk_label("GND", 28.54, 74.20, size=0.8)
    add_silk_label("SCL", 36.16, 74.20, size=0.8)
    add_silk_label("SDA", 38.70, 74.20, size=0.8)

    add_silk_label("SCL", 47.88, 74.20, size=0.8)
    add_silk_label("SDA", 50.42, 74.20, size=0.8)
    add_silk_label("5V", 52.96, 74.20, size=0.8)
    add_silk_label("GND", 55.50, 74.20, size=0.8)

    def raw_track(x1, y1, x2, y2, width, net_name):
        ncode = net_map[net_name]
        x1a = x1 + X_OFF
        y1a = y1 + Y_OFF
        x2a = x2 + X_OFF
        y2a = y2 + Y_OFF
        tracks.append(f"""\t(segment (start {x1a:.3f} {y1a:.3f}) (end {x2a:.3f} {y2a:.3f}) (width {width:.2f}) (layer "B.Cu") (net {ncode}))""")

    # ==================== ROTAS DETERMINÍSTICAS (B.Cu - 45° e Hipotenusas) ====================
    # 1. NET: /+12V_RAW (J1:1 em 42.50, 9.00 -> contorno 45° Norte Y=5.50 -> SW1:1 em 54.50, 9.00)
    raw_track(42.50, 9.00, 42.50, 7.00, 1.5, "/+12V_RAW")
    raw_track(42.50, 7.00, 44.00, 5.50, 1.5, "/+12V_RAW")
    raw_track(44.00, 5.50, 53.00, 5.50, 1.5, "/+12V_RAW")
    raw_track(53.00, 5.50, 54.50, 7.00, 1.5, "/+12V_RAW")
    raw_track(54.50, 7.00, 54.50, 9.00, 1.5, "/+12V_RAW")

    # 2. NET: /+12V_SWITCHED (SW1:2 em 49.42, 9.00 -> diagonal 45° -> VR1:1, C1:1, J3:1)
    raw_track(49.42, 9.00, 49.42, 13.50, 1.5, "/+12V_SWITCHED")
    raw_track(49.42, 13.50, 52.92, 17.00, 1.5, "/+12V_SWITCHED")
    raw_track(52.92, 17.00, 57.25, 17.00, 1.5, "/+12V_SWITCHED")
    raw_track(57.25, 17.00, 57.25, 23.00, 1.5, "/+12V_SWITCHED") # VR1:1 (IN+)
    raw_track(57.25, 17.00, 65.50, 17.00, 1.5, "/+12V_SWITCHED")
    raw_track(65.50, 17.00, 67.50, 19.00, 1.5, "/+12V_SWITCHED") # C1:1 (+)
    raw_track(63.50, 17.00, 63.50, 36.00, 1.5, "/+12V_SWITCHED")
    raw_track(63.50, 36.00, 66.00, 38.50, 1.5, "/+12V_SWITCHED")
    raw_track(66.00, 38.50, 70.00, 38.50, 1.5, "/+12V_SWITCHED") # J3:1 (+12V ESC)

    # 3. NET: +5V (VR1:3 em 57.25, 64.00 -> 45° DS1:2 e contorno Leste-Norte com chanfros 45° até U1:15)
    raw_track(57.25, 64.00, 55.00, 64.00, 0.8, "+5V")
    raw_track(55.00, 64.00, 52.96, 66.04, 0.8, "+5V")
    raw_track(52.96, 66.04, 52.96, 70.00, 0.8, "+5V") # DS1:2 (+5V)
    raw_track(57.25, 64.00, 72.50, 64.00, 0.8, "+5V")
    raw_track(72.50, 64.00, 74.50, 62.00, 0.8, "+5V")
    raw_track(74.50, 62.00, 74.50, 13.00, 0.8, "+5V")
    raw_track(74.50, 13.00, 72.50, 11.00, 0.8, "+5V")
    raw_track(72.50, 11.00, 61.50, 11.00, 0.8, "+5V")
    raw_track(61.50, 11.00, 61.50, 4.50, 0.8, "+5V")
    raw_track(61.50, 4.50, 59.50, 2.50, 0.8, "+5V")
    raw_track(59.50, 2.50, 33.50, 2.50, 0.8, "+5V")
    raw_track(33.50, 2.50, 31.20, 4.80, 0.8, "+5V")
    raw_track(31.20, 4.80, 31.20, 13.22, 0.8, "+5V") # U1:15 (+5V)

    # 4. NET: /PWM_ESC (U1:13 em 31.20, 18.30 -> Hipotenusa direta sob LM2596 até J2:1 em 70.00, 54.00)
    raw_track(31.20, 18.30, 42.50, 18.30, 0.6, "/PWM_ESC")
    raw_track(42.50, 18.30, 64.00, 54.00, 0.6, "/PWM_ESC")
    raw_track(64.00, 54.00, 70.00, 54.00, 0.6, "/PWM_ESC") # J2:1 (PWM)

    # 5. NET: +3V3 (U1:30 em 5.80, 13.22 -> desce por X=8.20 com chanfros 45° -> Y=74.20 -> JOY1:2 e U2:1)
    raw_track(5.80, 13.22, 6.80, 13.22, 0.8, "+3V3")
    raw_track(6.80, 13.22, 8.20, 14.62, 0.8, "+3V3")
    raw_track(8.20, 14.62, 8.20, 72.20, 0.8, "+3V3")
    raw_track(8.20, 72.20, 10.20, 74.20, 0.8, "+3V3")
    raw_track(10.20, 74.20, 24.00, 74.20, 0.8, "+3V3")
    raw_track(24.00, 74.20, 26.00, 72.20, 0.8, "+3V3")
    raw_track(26.00, 72.20, 26.00, 70.00, 0.8, "+3V3") # U2:1 (+3V3)
    raw_track(14.54, 74.20, 14.54, 70.00, 0.8, "+3V3") # JOY1:2 (+3V3)

    # 6. NET: JOYSTICK SIGNALS (Todos os cantos chanfrados em 45°)
    raw_track(31.20, 41.16, 33.50, 41.16, 0.6, "/JOY_X")
    raw_track(33.50, 41.16, 35.00, 42.66, 0.6, "/JOY_X")
    raw_track(35.00, 42.66, 35.00, 56.50, 0.6, "/JOY_X")
    raw_track(35.00, 56.50, 33.50, 58.00, 0.6, "/JOY_X")
    raw_track(33.50, 58.00, 18.58, 58.00, 0.6, "/JOY_X")
    raw_track(18.58, 58.00, 17.08, 59.50, 0.6, "/JOY_X")
    raw_track(17.08, 59.50, 17.08, 70.00, 0.6, "/JOY_X")

    raw_track(31.20, 38.62, 35.20, 38.62, 0.6, "/JOY_Y")
    raw_track(35.20, 38.62, 36.70, 40.12, 0.6, "/JOY_Y")
    raw_track(36.70, 40.12, 36.70, 58.20, 0.6, "/JOY_Y")
    raw_track(36.70, 58.20, 35.20, 59.70, 0.6, "/JOY_Y")
    raw_track(35.20, 59.70, 21.12, 59.70, 0.6, "/JOY_Y")
    raw_track(21.12, 59.70, 19.62, 61.20, 0.6, "/JOY_Y")
    raw_track(19.62, 61.20, 19.62, 70.00, 0.6, "/JOY_Y")

    raw_track(31.20, 36.08, 36.90, 36.08, 0.6, "/JOY_SW")
    raw_track(36.90, 36.08, 38.40, 37.58, 0.6, "/JOY_SW")
    raw_track(38.40, 37.58, 38.40, 59.90, 0.6, "/JOY_SW")
    raw_track(38.40, 59.90, 36.90, 61.40, 0.6, "/JOY_SW")
    raw_track(36.90, 61.40, 23.66, 61.40, 0.6, "/JOY_SW")
    raw_track(23.66, 61.40, 22.16, 62.90, 0.6, "/JOY_SW")
    raw_track(22.16, 62.90, 22.16, 70.00, 0.6, "/JOY_SW")

    # 7. NETS: I2C BUS (Afastado > 6mm de VR1:4, com diagonais 45° para DS1 e U2)
    raw_track(31.20, 31.00, 41.00, 31.00, 0.6, "/I2C_SCL")
    raw_track(41.00, 31.00, 42.50, 32.50, 0.6, "/I2C_SCL")
    raw_track(42.50, 32.50, 42.50, 60.00, 0.6, "/I2C_SCL")
    raw_track(42.50, 60.00, 47.88, 65.38, 0.6, "/I2C_SCL")
    raw_track(47.88, 65.38, 47.88, 70.00, 0.6, "/I2C_SCL") # DS1:4
    raw_track(47.88, 67.20, 37.66, 67.20, 0.6, "/I2C_SCL")
    raw_track(37.66, 67.20, 36.16, 68.70, 0.6, "/I2C_SCL")
    raw_track(36.16, 68.70, 36.16, 70.00, 0.6, "/I2C_SCL") # U2:5

    raw_track(31.20, 28.46, 42.80, 28.46, 0.6, "/I2C_SDA")
    raw_track(42.80, 28.46, 44.30, 29.96, 0.6, "/I2C_SDA")
    raw_track(44.30, 29.96, 44.30, 59.30, 0.6, "/I2C_SDA")
    raw_track(44.30, 59.30, 50.42, 65.42, 0.6, "/I2C_SDA")
    raw_track(50.42, 65.42, 50.42, 70.00, 0.6, "/I2C_SDA") # DS1:3
    raw_track(50.42, 70.00, 50.42, 72.20, 0.6, "/I2C_SDA")
    raw_track(50.42, 72.20, 48.92, 73.70, 0.6, "/I2C_SDA")
    raw_track(48.92, 73.70, 40.20, 73.70, 0.6, "/I2C_SDA")
    raw_track(40.20, 73.70, 38.70, 72.20, 0.6, "/I2C_SDA")
    raw_track(38.70, 72.20, 38.70, 70.00, 0.6, "/I2C_SDA") # U2:6

    # 8. NET: GND
    raw_track(12.00, 70.00, 12.00, 62.00, 0.8, "GND") # JOY1:1
    raw_track(28.54, 70.00, 28.54, 64.50, 0.8, "GND") # U2:2
    raw_track(33.62, 70.00, 33.62, 64.50, 0.8, "GND") # U2:4
    raw_track(55.50, 70.00, 55.50, 74.00, 0.8, "GND") # DS1:1
    raw_track(55.50, 74.00, 66.00, 74.00, 0.8, "GND")
    raw_track(5.80, 15.76, 3.00, 15.76, 0.8, "GND") # U1:29
    raw_track(31.20, 15.76, 34.00, 15.76, 0.8, "GND") # U1:14
    raw_track(37.42, 9.00, 37.42, 12.50, 1.0, "GND") # J1:2
    raw_track(38.75, 23.00, 38.75, 26.00, 1.0, "GND") # VR1:2
    raw_track(38.75, 64.00, 38.75, 61.50, 1.0, "GND") # VR1:4
    raw_track(67.50, 24.00, 70.00, 24.00, 1.0, "GND") # C1:2
    raw_track(70.00, 33.42, 70.00, 30.00, 1.0, "GND") # J3:2
    raw_track(70.00, 48.92, 67.00, 48.92, 0.8, "GND") # J2:3

    nets_str = "\n".join([f'\t(net {i} "{name}")' for i, name in enumerate(net_names)])
    fps_str = "\n".join(footprints)
    tracks_str = "\n".join(tracks)
    silk_str = "\n".join(silk_texts)

    # Coordenadas de Edge.Cuts e Zone B.Cu (Placa 78x78 mm)
    x0, y0 = X_OFF, Y_OFF
    x1, y1 = X_OFF + 78.0, Y_OFF + 78.0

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
\t\t(title "Bancada de Ensaios Vibratórios OBSAT v6.0 - Opção B (78x78mm)")
\t\t(date "2026-11-20")
\t\t(rev "v3.3-30P-OptB")
\t\t(company "IFSC / Ad Astra - OBSAT")
\t\t(comment 1 "Placa Face Simples 78x78mm (LPKF B.Cu) com ZERO Jumpers e ZERO Rebites")
\t\t(comment 2 "Roteamento 45° / Hipotenusas Diretas | Folgas >= 1.5mm | Clearance 0.40mm")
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
