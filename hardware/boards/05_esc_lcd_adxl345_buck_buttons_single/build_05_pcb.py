import os
import re
import math
import uuid
import subprocess

def uid():
    return str(uuid.uuid4())

BASE_DIR = os.path.dirname(os.path.abspath(__file__)).replace("\\", "/")
PCB_PATH = os.path.join(BASE_DIR, "05_esc_lcd_adxl345_buck_buttons_single.kicad_pcb").replace("\\", "/")
NET_PATH = os.path.join(BASE_DIR, "05_esc_lcd_adxl345_buck_buttons_single.net").replace("\\", "/")
STEP_ESP32 = "${KIPRJMOD}/3d_models/PCB_ESP32-38Pines.step"
STEP_LM2596 = "${KIPRJMOD}/3d_models/LM2596.step"

def parse_netlist(netlist_file):
    with open(netlist_file, 'r', encoding='utf-8') as f:
        content = f.read()

    nets = {}
    net_matches = re.findall(r'\(net\s+\(code\s+"?(\d+)"?\)\s+\(name\s+"([^"]+)"\)(.*?)\)\s*(?=\(net|\Z)', content, re.DOTALL)
    for code, name, nodes_block in net_matches:
        node_matches = re.findall(r'\(node\s+\(ref\s+"([^"]+)"\)\s+\(pin\s+"([^"]+)"\)', nodes_block)
        for ref, pin in node_matches:
            nets[(ref, pin)] = name
    return nets

def generate_pcb():
    pin_nets = parse_netlist(NET_PATH)
    
    # Net mapping
    net_names = ["", "GND", "/+12V_RAW", "/+12V_SWITCHED", "+5V", "+3V3", "/JOY_X", "/JOY_Y", "/JOY_SW", "/I2C_SDA", "/I2C_SCL", "/PWM_ESC"]
    net_map = {name: i for i, name in enumerate(net_names)}

    footprints = []
    tracks = []
    silk_texts = []

    def add_silk_label(text, x, y, rot=0, size=0.9):
        silk_texts.append(f"""\t(gr_text "{text}" (at {x:.3f} {y:.3f} {rot}) (layer "F.SilkS") (uuid "{uid()}")
\t\t(effects (font (size {size:.2f} {size:.2f}) (thickness 0.15))))""")

    def add_terminal_block_2p(ref, val, x, y, rot=180):
        # Com rot=180, pad 1 em (x, y) e pad 2 em (x-5.08, y), aberturas para NORTE
        p1_net = pin_nets.get((ref, "1"), "")
        p2_net = pin_nets.get((ref, "2"), "")
        c1 = net_map.get(p1_net, 0)
        c2 = net_map.get(p2_net, 0)
        footprints.append(f"""\t(footprint "TerminalBlock_Phoenix:TerminalBlock_Phoenix_MKDS-1,5-2-5.08_1x02_P5.08mm_Horizontal"
\t\t(layer "F.Cu") (uuid "{uid()}") (at {x:.3f} {y:.3f} {rot})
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

    def add_terminal_block_3p(ref, val, x, y, rot=90):
        # Com rot=90, pads em Y crescente, aberturas para LESTE
        p1_net = pin_nets.get((ref, "1"), "")
        p2_net = pin_nets.get((ref, "2"), "")
        p3_net = pin_nets.get((ref, "3"), "")
        c1 = net_map.get(p1_net, 0)
        c2 = net_map.get(p2_net, 0)
        c3 = net_map.get(p3_net, 0)
        footprints.append(f"""\t(footprint "TerminalBlock_Phoenix:TerminalBlock_Phoenix_MKDS-1,5-3-5.08_1x03_P5.08mm_Horizontal"
\t\t(layer "F.Cu") (uuid "{uid()}") (at {x:.3f} {y:.3f} {rot})
\t\t(property "Reference" "{ref}" (at 5.08 5.5 {rot}) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(property "Value" "{val}" (at 5.08 -5.5 {rot}) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(fp_rect (start -2.54 -2.54) (end 12.7 2.54) (stroke (width 0.15) (type solid)) (fill no) (layer "F.Fab") (uuid "{uid()}"))
\t\t(pad "1" thru_hole roundrect (at 0 0 {rot}) (size 2.5 2.5) (drill 1.3) (layers "*.Cu" "*.Mask") (roundrect_rratio 0.25)
\t\t\t(net {c1} "{p1_net}") (pinfunction "1") (pintype "passive") (uuid "{uid()}"))
\t\t(pad "2" thru_hole circle (at 5.08 0 {rot}) (size 2.5 2.5) (drill 1.3) (layers "*.Cu" "*.Mask")
\t\t\t(net {c2} "{p2_net}") (pinfunction "2") (pintype "passive") (uuid "{uid()}"))
\t\t(pad "3" thru_hole circle (at 10.16 0 {rot}) (size 2.5 2.5) (drill 1.3) (layers "*.Cu" "*.Mask")
\t\t\t(net {c3} "{p3_net}") (pinfunction "3") (pintype "passive") (uuid "{uid()}"))
\t\t(model "${{KICAD10_3DMODEL_DIR}}/TerminalBlock_Phoenix.3dshapes/TerminalBlock_Phoenix_MKDS-1,5-3-5.08_1x03_P5.08mm_Horizontal.step"
\t\t\t(offset (xyz 0 0 0))
\t\t\t(scale (xyz 1 1 1))
\t\t\t(rotate (xyz 0 0 0))
\t\t)
\t)""")

    def add_radial_cap(ref, val, x, y, rot=0):
        p1_net = pin_nets.get((ref, "1"), "")
        p2_net = pin_nets.get((ref, "2"), "")
        c1 = net_map.get(p1_net, 0)
        c2 = net_map.get(p2_net, 0)
        footprints.append(f"""\t(footprint "Capacitor_THT:CP_Radial_D12.5mm_P5.00mm"
\t\t(layer "F.Cu") (uuid "{uid()}") (at {x:.3f} {y:.3f} {rot})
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
        # Módulo LM2596 real baseado no STEP (41.0 mm x 18.5 mm entre furos)
        p1_net = pin_nets.get((ref, "1"), "")
        p2_net = pin_nets.get((ref, "2"), "")
        p3_net = pin_nets.get((ref, "3"), "")
        p4_net = pin_nets.get((ref, "4"), "")
        c1 = net_map.get(p1_net, 0)
        c2 = net_map.get(p2_net, 0)
        c3 = net_map.get(p3_net, 0)
        c4 = net_map.get(p4_net, 0)
        footprints.append(f"""\t(footprint "OBSAT_Footprints:LM2596_StepDown_Module"
\t\t(layer "F.Cu") (uuid "{uid()}") (at {x:.3f} {y:.3f})
\t\t(property "Reference" "{ref}" (at 0 -11.5 0) (layer "F.SilkS") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(property "Value" "{val}" (at 0 11.5 0) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(fp_rect (start -18.0 -8.0) (end 18.0 8.0) (stroke (width 0.15) (type solid)) (fill no) (layer "F.SilkS") (uuid "{uid()}"))
\t\t(pad "1" thru_hole roundrect (at -20.50 -9.25) (size 2.5 2.5) (drill 1.2) (layers "*.Cu" "*.Mask") (roundrect_rratio 0.25)
\t\t\t(net {c1} "{p1_net}") (pinfunction "IN+") (pintype "power_in") (uuid "{uid()}"))
\t\t(pad "2" thru_hole circle (at -20.50 9.25) (size 2.5 2.5) (drill 1.2) (layers "*.Cu" "*.Mask")
\t\t\t(net {c2} "{p2_net}") (pinfunction "IN-") (pintype "power_in") (uuid "{uid()}"))
\t\t(pad "3" thru_hole circle (at 20.50 -9.25) (size 2.5 2.5) (drill 1.2) (layers "*.Cu" "*.Mask")
\t\t\t(net {c3} "{p3_net}") (pinfunction "OUT+") (pintype "power_out") (uuid "{uid()}"))
\t\t(pad "4" thru_hole circle (at 20.50 9.25) (size 2.5 2.5) (drill 1.2) (layers "*.Cu" "*.Mask")
\t\t\t(net {c4} "{p4_net}") (pinfunction "OUT-") (pintype "power_in") (uuid "{uid()}"))
\t\t(model "{STEP_LM2596}"
\t\t\t(offset (xyz 4.19 -36.69 -21.8))
\t\t\t(scale (xyz 1 1 1))
\t\t\t(rotate (xyz 0 0 0))
\t\t)
\t)""")

    def add_esp32_devkit_38p(ref, val, x, y, rot=90):
        pads_str = []
        for i in range(19):
            pin_num = str(i + 1)
            py = -22.86 + i * 2.54
            pnet = pin_nets.get((ref, pin_num), "")
            pcode = net_map.get(pnet, 0)
            pad_shape = "roundrect" if i == 0 else "circle"
            pads_str.append(f"""\t\t(pad "{pin_num}" thru_hole {pad_shape} (at -12.70 {py:.2f}) (size 2.0 2.0) (drill 1.0) (layers "*.Cu" "*.Mask") (roundrect_rratio 0.25)
\t\t\t(net {pcode} "{pnet}") (pinfunction "{pin_num}") (pintype "passive") (uuid "{uid()}"))""")

        for i in range(19):
            pin_num = str(i + 20)
            py = -22.86 + i * 2.54
            pnet = pin_nets.get((ref, pin_num), "")
            pcode = net_map.get(pnet, 0)
            pad_shape = "roundrect" if i == 0 else "circle"
            pads_str.append(f"""\t\t(pad "{pin_num}" thru_hole {pad_shape} (at 12.70 {py:.2f}) (size 2.0 2.0) (drill 1.0) (layers "*.Cu" "*.Mask") (roundrect_rratio 0.25)
\t\t\t(net {pcode} "{pnet}") (pinfunction "{pin_num}") (pintype "passive") (uuid "{uid()}"))""")

        all_pads = "\n".join(pads_str)
        footprints.append(f"""\t(footprint "OBSAT_Footprints:ESP32_DEVKIT_V1_38PIN"
\t\t(layer "F.Cu") (uuid "{uid()}") (at {x:.3f} {y:.3f} {rot})
\t\t(property "Reference" "{ref}" (at 0 -26.0 {rot}) (layer "F.SilkS") (uuid "{uid()}") (effects (font (size 1.2 1.2) (thickness 0.15))))
\t\t(property "Value" "{val}" (at 0 26.0 {rot}) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1.2 1.2) (thickness 0.15))))
\t\t(fp_rect (start -14.0 -25.0) (end 14.0 25.0) (stroke (width 0.15) (type solid)) (fill no) (layer "F.Fab") (uuid "{uid()}"))
{all_pads}
\t\t(model "${{KICAD10_3DMODEL_DIR}}/Connector_PinSocket_2.54mm.3dshapes/PinSocket_1x19_P2.54mm_Vertical.step"
\t\t\t(offset (xyz -12.70 22.86 0))
\t\t\t(scale (xyz 1 1 1))
\t\t\t(rotate (xyz 0 0 0))
\t\t)
\t\t(model "${{KICAD10_3DMODEL_DIR}}/Connector_PinSocket_2.54mm.3dshapes/PinSocket_1x19_P2.54mm_Vertical.step"
\t\t\t(offset (xyz 12.70 22.86 0))
\t\t\t(scale (xyz 1 1 1))
\t\t\t(rotate (xyz 0 0 0))
\t\t)
\t\t(model "{STEP_ESP32}"
\t\t\t(offset (xyz 0 0 5.5))
\t\t\t(scale (xyz 1 1 1))
\t\t\t(rotate (xyz -90 0 0))
\t\t)
\t)""")

    def add_pin_header_1x_horizontal(ref, val, x, y, n_pins):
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
        total_len = (n_pins - 1) * 2.54
        footprints.append(f"""\t(footprint "Connector_PinHeader_2.54mm:PinHeader_1x{n_pins:02d}_P2.54mm_Horizontal"
\t\t(layer "F.Cu") (uuid "{uid()}") (at {x:.3f} {y:.3f})
\t\t(property "Reference" "{ref}" (at {total_len/2:.2f} -3.2 0) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(property "Value" "{val}" (at {total_len/2:.2f} 3.2 0) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(fp_rect (start -1.27 -1.27) (end {total_len + 1.27:.2f} 1.27) (stroke (width 0.15) (type solid)) (fill no) (layer "F.Fab") (uuid "{uid()}"))
{all_pads}
\t\t(model "${{KICAD10_3DMODEL_DIR}}/Connector_PinHeader_2.54mm.3dshapes/PinHeader_1x{n_pins:02d}_P2.54mm_Vertical.step"
\t\t\t(offset (xyz 0 0 0))
\t\t\t(scale (xyz 1 1 1))
\t\t\t(rotate (xyz 0 0 -90))
\t\t)
\t)""")

    def add_wire_jumper(ref, val, x1, y1, x2, y2, net_name):
        ncode = net_map.get(net_name, 0)
        dx = x2 - x1
        dy = y2 - y1
        length = math.hypot(dx, dy)
        # Recuo de 1.3 mm das ilhas para serigrafia não sobrepor máscara de solda
        if length > 2.6:
            sx = 1.3 * (dx / length)
            sy = 1.3 * (dy / length)
            ex = dx - sx
            ey = dy - sy
        else:
            sx, sy, ex, ey = 0, 0, dx, dy

        footprints.append(f"""\t(footprint "OBSAT_Footprints:Wire_Jumper"
\t\t(layer "F.Cu") (uuid "{uid()}") (at {x1:.3f} {y1:.3f})
\t\t(property "Reference" "{ref}" (at {dx/2:.2f} -1.8 0) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 0.8 0.8) (thickness 0.12))))
\t\t(property "Value" "{val}" (at {dx/2:.2f} 1.8 0) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 0.8 0.8) (thickness 0.12))))
\t\t(fp_line (start {sx:.3f} {sy:.3f}) (end {ex:.3f} {ey:.3f}) (stroke (width 0.20) (type solid)) (layer "F.SilkS") (uuid "{uid()}"))
\t\t(pad "1" thru_hole circle (at 0 0) (size 1.8 1.8) (drill 0.9) (layers "*.Cu" "*.Mask")
\t\t\t(net {ncode} "{net_name}") (pinfunction "1") (pintype "passive") (uuid "{uid()}"))
\t\t(pad "2" thru_hole circle (at {dx:.3f} {dy:.3f}) (size 1.8 1.8) (drill 0.9) (layers "*.Cu" "*.Mask")
\t\t\t(net {ncode} "{net_name}") (pinfunction "2") (pintype "passive") (uuid "{uid()}"))
\t)""")
        # F.Cu track for DRC electrical continuity
        tracks.append(f"""\t(segment (start {x1:.3f} {y1:.3f}) (end {x2:.3f} {y2:.3f}) (width 0.60) (layer "F.Cu") (net {ncode}))""")

    def add_mounting_hole(ref, x, y):
        footprints.append(f"""\t(footprint "MountingHole:MountingHole_3.2mm_M3"
\t\t(layer "F.Cu") (uuid "{uid()}") (at {x:.3f} {y:.3f})
\t\t(property "Reference" "{ref}" (at 0 -2.5 0) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(property "Value" "MountingHole_3.2mm_M3" (at 0 2.5 0) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(pad "" np_thru_hole circle (at 0 0) (size 3.2 3.2) (drill 3.2) (layers "*.Cu" "*.Mask") (uuid "{uid()}"))
\t)""")

    # 4 Furos M3 na placa de 100 x 70 mm
    add_mounting_hole("H1", 4.0, 4.0)
    add_mounting_hole("H2", 96.0, 4.0)
    add_mounting_hole("H3", 4.0, 66.0)
    add_mounting_hole("H4", 96.0, 66.0)

    # Componentes de Potência Topo - Bornes rotacionados 180° (aberturas voltadas para o NORTE / fora da placa)
    # J1: Jack P4 / Borne 12V In em x=16.08, y=8.50, rot=180 -> Pad 1 em 16.08 (+12V), Pad 2 em 11.00 (GND)
    add_terminal_block_2p("J1", "Jack P4 / Borne 12V", 16.08, 8.50, rot=180)
    # SW1: Chave KCD1 em x=27.08, y=8.50, rot=180 -> Pad 1 em 27.08 (+12V_RAW), Pad 2 em 22.00 (+12V_SWITCHED)
    add_terminal_block_2p("SW1", "Chave KCD1", 27.08, 8.50, rot=180)

    # C1: Capacitor Radial 470uF / 50V em x=28.00, y=21.50 -> folga > 2.5 mm de SW1 e de VR1!
    add_radial_cap("C1", "470uF / 50V", 28.00, 21.50, rot=0)

    # VR1: Módulo LM2596 (12V->5V) centralizado em x=63.00, y=16.50
    # Furos reais: IN+ em (42.50, 7.25), IN- em (42.50, 25.75), OUT+ em (83.50, 7.25), OUT- em (83.50, 25.75)
    add_lm2596_module("VR1", "Módulo LM2596 (12V->5V)", 63.00, 16.50)

    # J3: Borne Potência ESC 12V alinhado à borda Leste (rot=90, aberturas para o LESTE)
    # Pad 1 em (94.50, 16.58) [+12V_SWITCHED], Pad 2 em (94.50, 11.50) [GND]
    # Folga de > 4.5 mm da cabeça do parafuso H2 (96, 4) e borda Leste totalmente livre
    add_terminal_block_2p("J3", "Potência ESC 12V", 94.50, 16.58, rot=90)

    # Central ESP32 DevKit 38P centralizado em x=49.00, y=44.00 (placa 100mm)
    # Linha Norte (y=31.30): Pinos 20 a 38 de x=26.14 a x=71.86
    # Linha Sul (y=56.70): Pinos 1 a 19 de x=26.14 a x=71.86
    add_esp32_devkit_38p("U1", "ESP32 DevKit V1 (38P)", 49.00, 44.00, rot=90)

    # Conectores Horizontais Inferiores (Y=63.50)
    # DS1 (Display LCD 16x2): x=11.50 -> pinos em 11.50, 14.04, 16.58, 19.12
    add_pin_header_1x_horizontal("DS1", "Display LCD 16x2 I2C", 11.50, 63.50, 4)
    # JOY1 (Joystick): x=31.22 -> pinos em 31.22, 33.76, 36.30, 38.84, 41.38 (alinhados aos pinos 5, 6, 7 da ESP32!)
    add_pin_header_1x_horizontal("JOY1", "Joystick VRx,VRy,SW", 31.22, 63.50, 5)
    # U2 (GY-291 ADXL345): x=51.50 -> pinos de 51.50 a 69.28
    add_pin_header_1x_horizontal("U2", "GY-291 ADXL345", 51.50, 63.50, 8)
    # J2 (Conector Sinal ESC): x=80.00 -> pinos em 80.00, 82.54, 85.08
    add_pin_header_1x_horizontal("J2", "Conector Sinal ESC", 80.00, 63.50, 3)

    # ==================== WIRE JUMPERS ====================
    # JMP1: +5V levando alimentação para DS1:2 em Y=51.00 (horizontal de 71.86 a 14.04)
    add_wire_jumper("JMP1", "Wire Jumper +5V", 71.86, 51.00, 14.04, 51.00, "+5V")

    # JMP2: +3V3 de U1:1 (26.14, 56.70) para JOY1:2 (+3V3 em 33.76, 63.50)
    # Pad 1 em (26.14, 59.20), Pad 2 em (31.50, 59.20) -> à esquerda de JOY1:2
    add_wire_jumper("JMP2", "Wire Jumper +3V3 Joy", 26.14, 59.20, 31.50, 59.20, "+3V3")

    # JMP3: +3V3 pulando os 3 sinais do Joystick (VRX, VRY, SW) entre X=33.76 e X=43.50 em Y=59.20
    # Pad 1 em (33.76, 59.20), Pad 2 em (43.50, 59.20)
    add_wire_jumper("JMP3", "Wire Jumper +3V3 ADXL", 33.76, 59.20, 43.50, 59.20, "+3V3")

    # JMP4: /PWM_ESC pulando a trilha de +5V no corredor leste em Y=28.50 (fora do ESP32 e de VR1)
    # Pad 1 em (74.00, 28.50), Pad 2 em (80.00, 28.50)
    add_wire_jumper("JMP4", "Wire Jumper PWM", 74.00, 28.50, 80.00, 28.50, "/PWM_ESC")

    # JMP5: /I2C_SDA vertical no corredor livre a leste do ADXL345 em X=74.00 (folga segura de 2.7mm para Edge.Cuts)
    # Pad 1 em (74.00, 67.30), Pad 2 em (74.00, 60.10)
    add_wire_jumper("JMP5", "Wire Jumper SDA", 74.00, 67.30, 74.00, 60.10, "/I2C_SDA")

    # ==================== SERIGRAFIA DE PINAGEM (PINOUT LABELS) ====================
    # Bornes de Potência Topo (borda norte externa, 100% visíveis na entrada dos fios)
    add_silk_label("12V IN", 13.54, 1.40, size=0.8)
    add_silk_label("GND", 11.00, 3.20, size=0.8)
    add_silk_label("+12V", 16.08, 3.20, size=0.8)

    add_silk_label("CHAVE", 24.54, 1.40, size=0.8)
    add_silk_label("OUT", 22.00, 3.20, size=0.8)
    add_silk_label("IN", 27.08, 3.20, size=0.8)

    # Borne Potência J3 (12V ESC) - Alinhado no Leste à esquerda dos parafusos (X=88.00)
    add_silk_label("GND", 88.00, 11.50, size=0.8)
    add_silk_label("+12V", 88.00, 16.58, size=0.8)
    add_silk_label("12V ESC", 88.00, 7.50, size=0.8)

    # Capacitor C1 470uF (área livre à esquerda do corpo de C1, 100% desobstruída)
    add_silk_label("+", 19.50, 20.00, size=1.0)
    add_silk_label("-", 19.50, 23.00, size=1.0)
    add_silk_label("470uF", 19.50, 26.00, size=0.8)

    # Módulo LM2596 (serigrafia externa)
    add_silk_label("IN+", 42.50, 3.50, size=0.8)
    add_silk_label("IN-", 42.50, 29.50, size=0.8)
    add_silk_label("OUT+", 83.50, 3.50, size=0.8)

    # Conectores Inferiores
    add_silk_label("GND", 11.50, 67.0)
    add_silk_label("5V", 14.04, 67.0)
    add_silk_label("SDA", 16.58, 67.0)
    add_silk_label("SCL", 19.12, 67.0)

    add_silk_label("GND", 31.22, 67.0)
    add_silk_label("3V3", 33.76, 67.0)
    add_silk_label("VRX", 36.30, 67.0)
    add_silk_label("VRY", 38.84, 67.0)
    add_silk_label("SW", 41.38, 67.0)

    add_silk_label("3V3", 51.50, 67.0)
    add_silk_label("GND", 54.04, 67.0)
    add_silk_label("CS", 56.58, 67.0)
    add_silk_label("SDO", 59.12, 67.0)
    add_silk_label("SDA", 61.66, 67.0)
    add_silk_label("SCL", 64.20, 67.0)
    add_silk_label("IT1", 66.74, 67.0)
    add_silk_label("IT2", 69.28, 67.0)

    add_silk_label("PWM", 80.00, 67.0)
    add_silk_label("NC", 82.54, 67.0)
    add_silk_label("GND", 85.08, 67.0)

    # Identificações da ESP32
    add_silk_label("3V3", 26.14, 54.5, size=0.8)
    add_silk_label("VIN", 71.86, 54.5, size=0.8)
    add_silk_label("SCL", 31.22, 33.5, size=0.8)
    add_silk_label("SDA", 38.84, 33.5, size=0.8)
    add_silk_label("PWM", 46.46, 33.5, size=0.8)

    def raw_track(x1, y1, x2, y2, width, net_name):
        ncode = net_map[net_name]
        tracks.append(f"""\t(segment (start {x1:.3f} {y1:.3f}) (end {x2:.3f} {y2:.3f}) (width {width:.2f}) (layer "B.Cu") (net {ncode}))""")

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
    # 1. NET: /+12V_RAW (J1:1 at 16.08, 8.5 -> SW1:1 at 27.08, 8.5)
    # Corre por cima em Y=4.50
    track_miter(16.08, 8.50, 16.08, 4.50, 1.5, "/+12V_RAW", miter=1.5, first_axis='Y')
    raw_track(16.08, 4.50, 27.08, 4.50, 1.5, "/+12V_RAW")
    track_miter(27.08, 4.50, 27.08, 8.50, 1.5, "/+12V_RAW", miter=1.5, first_axis='Y')

    # 2. NET: /+12V_SWITCHED (SW1:2 at 22.00, 8.5 -> C1:1 at 28.00, 21.50 & VR1:1 at 42.50, 7.25 & J3:1 at 94.08, 8.5)
    # SW1:2 desce para C1:1 (+) em (28.00, 21.50) sem cruzar com nada
    track_miter(22.00, 8.50, 22.00, 15.50, 1.5, "/+12V_SWITCHED", miter=1.5, first_axis='Y')
    track_miter(22.00, 15.50, 28.00, 21.50, 1.5, "/+12V_SWITCHED", miter=1.5, first_axis='X')
    # De (22.00, 14.00), derivação contorna C1 por cima até VR1:1 IN+ (42.50, 7.25)
    raw_track(22.00, 14.00, 36.00, 14.00, 1.5, "/+12V_SWITCHED")
    raw_track(36.00, 14.00, 36.00, 7.25, 1.5, "/+12V_SWITCHED")
    raw_track(36.00, 7.25, 42.50, 7.25, 1.5, "/+12V_SWITCHED")
    # De VR1:1 (42.50, 7.25), segue por Y=2.50 até X=90.00 e desce até J3:1 (94.50, 16.58) com folga contornando J3:2 (94.50, 11.50) e folga ampla de 2.75mm para VR1:3
    raw_track(42.50, 7.25, 42.50, 2.50, 1.5, "/+12V_SWITCHED")
    raw_track(42.50, 2.50, 90.00, 2.50, 1.5, "/+12V_SWITCHED")
    raw_track(90.00, 2.50, 90.00, 16.58, 1.5, "/+12V_SWITCHED")
    raw_track(90.00, 16.58, 94.50, 16.58, 1.5, "/+12V_SWITCHED")

    # 3. NET: +5V
    # VR1:3 (83.50, 7.25) desce pela lateral leste em X=77.00 (centralizada entre pads de JMP4 com folga de 1.70mm) até U1:19 (71.86, 56.70)
    track_miter(83.50, 7.25, 77.00, 15.00, 0.8, "+5V", miter=1.5, first_axis='Y')
    raw_track(77.00, 15.00, 77.00, 56.70, 0.8, "+5V")
    raw_track(77.00, 56.70, 71.86, 56.70, 0.8, "+5V") # U1:19 VIN
    # Conexão U1:19 para JMP1:1 em (71.86, 51.00)
    raw_track(71.86, 56.70, 71.86, 51.00, 0.8, "+5V")
    # De JMP1:2 (14.04, 51.00) desce direto para DS1:2 (14.04, 63.50)
    raw_track(14.04, 51.00, 14.04, 63.50, 0.8, "+5V")

    # 4. NET: +3V3
    # U1:1 (26.14, 56.70) desce 2.5 mm até JMP2:1 (26.14, 59.20)
    raw_track(26.14, 56.70, 26.14, 59.20, 0.8, "+3V3")
    # De JMP2:2 (31.50, 59.20) conecta a JOY1:2 (33.76, 63.50) e a JMP3:1 (33.76, 59.20)
    track_miter(31.50, 59.20, 33.76, 63.50, 0.8, "+3V3", miter=0.8, first_axis='X')
    raw_track(33.76, 63.50, 33.76, 59.20, 0.8, "+3V3")
    # De JMP3:2 (43.50, 59.20), corre horizontal até U2:1 (51.50, 59.20) e desce até U2:1 (51.50, 63.50)
    raw_track(43.50, 59.20, 51.50, 59.20, 0.8, "+3V3")
    raw_track(51.50, 59.20, 51.50, 63.50, 0.8, "+3V3")
    # Derivação de U2:1 (51.50, 59.20) para U2:3 (56.58, 63.50) contornando U2:2 por cima em Y=59.20
    raw_track(51.50, 59.20, 56.58, 59.20, 0.8, "+3V3")
    track_miter(56.58, 59.20, 56.58, 63.50, 0.8, "+3V3", miter=0.8, first_axis='Y')

    # 5. NET: JOYSTICK SIGNALS (Descidas verticais diretas em B.Cu)
    raw_track(36.30, 56.70, 36.30, 63.50, 0.6, "/JOY_X") # U1:5 -> JOY1:3
    raw_track(38.84, 56.70, 38.84, 63.50, 0.6, "/JOY_Y") # U1:6 -> JOY1:4
    raw_track(41.38, 56.70, 41.38, 63.50, 0.6, "/JOY_SW") # U1:7 -> JOY1:5

    # 6. NET: /PWM_ESC (U1:28 at 46.46, 31.30 -> JMP4 at Y=28.50 -> J2:1 at 80.00, 63.50)
    track_miter(46.46, 31.30, 46.46, 28.50, 0.6, "/PWM_ESC", miter=0.8, first_axis='Y')
    raw_track(46.46, 28.50, 74.00, 28.50, 0.6, "/PWM_ESC") # para JMP4:1
    raw_track(80.00, 28.50, 80.00, 63.50, 0.6, "/PWM_ESC") # de JMP4:2 para J2:1

    # 7. NET: /I2C_SDA (U1:25 at 38.84, 31.30 -> DS1:3 at 16.58, 63.50 & U2:5 at 61.66, 63.50)
    track_miter(38.84, 31.30, 38.84, 26.50, 0.6, "/I2C_SDA", miter=1.5, first_axis='Y')
    track_miter(38.84, 26.50, 16.58, 26.50, 0.6, "/I2C_SDA", miter=1.5, first_axis='X')
    raw_track(16.58, 26.50, 16.58, 63.50, 0.6, "/I2C_SDA") # DS1:3
    # Contorno inferior mais externo em Y=67.30 até JMP5:1 em (74.00, 67.30) com folga segura para Edge.Cuts
    track_miter(16.58, 63.50, 16.58, 67.30, 0.6, "/I2C_SDA", miter=1.0, first_axis='Y')
    raw_track(16.58, 67.30, 74.00, 67.30, 0.6, "/I2C_SDA")
    # De JMP5:2 (74.00, 60.10), corre para a esquerda em Y=60.10 até X=61.66 e desce para U2:5 (61.66, 63.50)
    raw_track(74.00, 60.10, 61.66, 60.10, 0.6, "/I2C_SDA")
    track_miter(61.66, 60.10, 61.66, 63.50, 0.6, "/I2C_SDA", miter=0.8, first_axis='Y') # U2:5!

    # 8. NET: /I2C_SCL (U1:22 at 31.22, 31.30 -> DS1:4 at 19.12, 63.50 & U2:6 at 64.20, 63.50)
    track_miter(31.22, 31.30, 31.22, 28.50, 0.6, "/I2C_SCL", miter=1.5, first_axis='Y')
    track_miter(31.22, 28.50, 19.12, 28.50, 0.6, "/I2C_SCL", miter=1.5, first_axis='X')
    raw_track(19.12, 28.50, 19.12, 63.50, 0.6, "/I2C_SCL") # DS1:4
    # Contorno inferior direto em Y=66.00 até U2:6 (64.20, 63.50) em B.Cu puro sem cruzar com nada
    track_miter(19.12, 63.50, 19.12, 66.00, 0.6, "/I2C_SCL", miter=1.0, first_axis='Y')
    raw_track(19.12, 66.00, 64.20, 66.00, 0.6, "/I2C_SCL")
    track_miter(64.20, 66.00, 64.20, 63.50, 0.6, "/I2C_SCL", miter=1.0, first_axis='Y') # U2:6!

    # 9. STUBS TÉRMICOS DE GND PARA A ZONA B.Cu
    raw_track(11.00, 8.50, 11.00, 12.00, 1.0, "GND") # J1:2
    raw_track(33.00, 21.50, 33.00, 17.50, 1.0, "GND") # C1:2 (-)
    raw_track(42.50, 25.75, 42.50, 28.50, 1.0, "GND") # VR1:2 IN-
    raw_track(83.50, 25.75, 83.50, 28.50, 1.0, "GND") # VR1:4 OUT-
    raw_track(94.50, 11.50, 97.50, 11.50, 1.0, "GND") # J3:2 (para plano B.Cu a leste)
    raw_track(26.14, 31.30, 26.14, 34.00, 0.8, "GND") # U1:20
    raw_track(41.38, 31.30, 41.38, 34.00, 0.8, "GND") # U1:26
    raw_track(59.16, 56.70, 59.16, 53.00, 0.8, "GND") # U1:14
    raw_track(11.50, 63.50, 9.00, 63.50, 0.8, "GND") # DS1:1
    raw_track(31.22, 63.50, 28.50, 63.50, 0.8, "GND") # JOY1:1
    raw_track(85.08, 63.50, 88.00, 63.50, 0.8, "GND") # J2:3

    nets_str = "\n".join([f'\t(net {i} "{name}")' for i, name in enumerate(net_names)])
    fps_str = "\n".join(footprints)
    tracks_str = "\n".join(tracks)
    silk_str = "\n".join(silk_texts)

    zone_bcu = f"""\t(zone (net {net_map['GND']}) (net_name "GND") (layer "B.Cu") (uuid "{uid()}")
\t\t(hatch edge 0.5)
\t\t(connect_pads (clearance 0.40))
\t\t(min_thickness 0.25)
\t\t(filled_areas_thickness no)
\t\t(fill (thermal_gap 0.40) (thermal_bridge_width 0.50))
\t\t(polygon
\t\t\t(pts
\t\t\t\t(xy -0.5 -0.5)
\t\t\t\t(xy 100.5 -0.5)
\t\t\t\t(xy 100.5 70.5)
\t\t\t\t(xy -0.5 70.5)
\t\t\t)
\t\t)
\t)"""

    pcb_content = f"""(kicad_pcb
\t(version 20240108)
\t(generator "build_05_pcb")
\t(generator_version "10.0")
\t(general
\t\t(thickness 1.6)
\t\t(legacy_teardrops no)
\t)
\t(paper "A4")
\t(title_block
\t\t(title "Bancada de Ensaios Vibratórios OBSAT - Face Simples (Single-Layer)")
\t\t(date "2026-10-28")
\t\t(rev "v5.1")
\t\t(company "IFSC / Ad Astra - OBSAT")
\t\t(comment 1 "Placa Face Simples 100x70mm (LPKF B.Cu) com Wire Jumpers e LM2596/ESP32 3D")
\t)
\t(layers
\t\t(0 "F.Cu" signal)
\t\t(31 "B.Cu" signal)
\t\t(36 "B.SilkS" user "B.Silkscreen")
\t\t(37 "F.SilkS" user "F.Silkscreen")
\t\t(38 "B.Mask" user)
\t\t(39 "F.Mask" user)
\t\t(40 "Edge.Cuts" user)
\t\t(45 "Margin" user)
\t)
\t(setup
\t\t(pad_to_mask_clearance 0.05)
\t\t(allow_soldermask_bridges_in_footprints no)
\t\t(pcbplotparams
\t\t\t(layerselection 0x00010fc_ffffffff)
\t\t\t(plot_on_all_layers_selection 0x0000000_00000000)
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
\t(gr_line (start 0 0) (end 100 0) (stroke (width 0.15) (type solid)) (layer "Edge.Cuts") (uuid "{uid()}"))
\t(gr_line (start 100 0) (end 100 70) (stroke (width 0.15) (type solid)) (layer "Edge.Cuts") (uuid "{uid()}"))
\t(gr_line (start 100 70) (end 0 70) (stroke (width 0.15) (type solid)) (layer "Edge.Cuts") (uuid "{uid()}"))
\t(gr_line (start 0 70) (end 0 0) (stroke (width 0.15) (type solid)) (layer "Edge.Cuts") (uuid "{uid()}"))

{fps_str}
{tracks_str}
{silk_str}
{zone_bcu}
)
"""
    with open(PCB_PATH, "w", encoding="utf-8") as f:
        f.write(pcb_content)
    print(f"Arquivo PCB gerado com sucesso em: {PCB_PATH}")

if __name__ == "__main__":
    generate_pcb()
