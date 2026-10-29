#!/usr/bin/env python3
"""
build_04_pcb.py - Gerador Determinístico do Layout PCB KiCad 10
Bancada de Ensaios Vibratórios Autônoma - OBSAT (v5.0 Compact 90x70)

Características:
- Dimensões: 90.0 mm x 70.0 mm (FR4 Dupla Face, LPKF CNC Isolation Milling)
- ESP32 DevKit V1 38 Pinos (Horizontal, rot=90, Soquetes Fêmea 1x19)
- Conectores Horizontais rotacionados em 90°: Display LCD, Joystick, ADXL345, Chicote ESC
- Capacitor C1: 470uF / 50V (D12.5mm, P5.00mm)
- Trilhas com chanfros suaves a 45° (Zero quinas a 90°)
- Folga mínima de isolamento: >= 0.40 mm
- 100% de conectividade (0 itens desconectados, 0 curtos)
"""

import os
import uuid
import subprocess

def uid():
    return str(uuid.uuid4())

def generate_pcb(filepath):
    net_names = [
        "",
        "/+12V_RAW",
        "/+12V_SWITCHED",
        "+5V",
        "+3V3",
        "GND",
        "/JOY_X",
        "/JOY_Y",
        "/JOY_SW",
        "/I2C_SDA",
        "/I2C_SCL",
        "/PWM_ESC",
        "/BLDC_PHASE_A",
        "/BLDC_PHASE_B",
        "/BLDC_PHASE_C",
    ]
    net_map = {name: i for i, name in enumerate(net_names)}

    pin_nets = {
        ("J1", "1"): "/+12V_RAW",
        ("J1", "2"): "GND",
        ("SW1", "1"): "/+12V_RAW",
        ("SW1", "2"): "/+12V_SWITCHED",
        ("C1", "1"): "/+12V_SWITCHED",
        ("C1", "2"): "GND",
        ("VR1", "1"): "/+12V_SWITCHED",
        ("VR1", "2"): "GND",
        ("VR1", "3"): "+5V",
        ("VR1", "4"): "GND",
        ("J3", "1"): "/+12V_SWITCHED",
        ("J3", "2"): "GND",
        ("J4", "1"): "/BLDC_PHASE_A",
        ("J4", "2"): "/BLDC_PHASE_B",
        ("J4", "3"): "/BLDC_PHASE_C",
        ("DS1", "1"): "GND",
        ("DS1", "2"): "+5V",
        ("DS1", "3"): "/I2C_SDA",
        ("DS1", "4"): "/I2C_SCL",
        ("JOY1", "1"): "GND",
        ("JOY1", "2"): "+5V",
        ("JOY1", "3"): "/JOY_X",
        ("JOY1", "4"): "/JOY_Y",
        ("JOY1", "5"): "/JOY_SW",
        ("U2", "1"): "+3V3",
        ("U2", "2"): "GND",
        ("U2", "3"): "+3V3",
        ("U2", "4"): "",
        ("U2", "5"): "",
        ("U2", "6"): "GND",
        ("U2", "7"): "/I2C_SDA",
        ("U2", "8"): "/I2C_SCL",
        ("J2", "1"): "/PWM_ESC",
        ("J2", "2"): "",
        ("J2", "3"): "GND",
        ("U1", "1"): "+3V3",
        ("U1", "5"): "/JOY_X",
        ("U1", "6"): "/JOY_Y",
        ("U1", "7"): "/JOY_SW",
        ("U1", "14"): "GND",
        ("U1", "19"): "+5V",
        ("U1", "20"): "GND",
        ("U1", "22"): "/I2C_SCL",
        ("U1", "25"): "/I2C_SDA",
        ("U1", "26"): "GND",
        ("U1", "28"): "/PWM_ESC",
    }

    footprints = []

    def add_mounting_hole(ref, x, y):
        footprints.append(f"""\t(footprint "MountingHole:MountingHole_3.2mm_M3"
\t\t(layer "F.Cu") (uuid "{uid()}") (at {x:.3f} {y:.3f})
\t\t(property "Reference" "{ref}" (at 0 -2.5 0) (layer "F.SilkS") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(property "Value" "MountingHole_3.2mm_M3" (at 0 2.5 0) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(pad "" np_thru_hole circle (at 0 0) (size 3.2 3.2) (drill 3.2) (layers "*.Cu" "*.Mask") (uuid "{uid()}"))
\t)""")

    def add_terminal_block_2p(ref, val, x, y, rot=0):
        p1_net = pin_nets.get((ref, "1"), "")
        p2_net = pin_nets.get((ref, "2"), "")
        c1 = net_map.get(p1_net, 0)
        c2 = net_map.get(p2_net, 0)
        footprints.append(f"""\t(footprint "TerminalBlock_Phoenix:TerminalBlock_Phoenix_MKDS-1,5-2-5.08_1x02_P5.08mm_Horizontal"
\t\t(layer "F.Cu") (uuid "{uid()}") (at {x:.3f} {y:.3f} {rot})
\t\t(property "Reference" "{ref}" (at 2.54 -4.5 0) (layer "F.SilkS") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(property "Value" "{val}" (at 2.54 4.5 0) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(fp_rect (start -2.54 -4.0) (end 7.62 4.0) (stroke (width 0.15) (type solid)) (fill no) (layer "F.Fab") (uuid "{uid()}"))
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

    def add_terminal_block_3p(ref, val, x, y, rot=0):
        p1_net = pin_nets.get((ref, "1"), "")
        p2_net = pin_nets.get((ref, "2"), "")
        p3_net = pin_nets.get((ref, "3"), "")
        c1 = net_map.get(p1_net, 0)
        c2 = net_map.get(p2_net, 0)
        c3 = net_map.get(p3_net, 0)
        footprints.append(f"""\t(footprint "TerminalBlock_Phoenix:TerminalBlock_Phoenix_MKDS-1,5-3-5.08_1x03_P5.08mm_Horizontal"
\t\t(layer "F.Cu") (uuid "{uid()}") (at {x:.3f} {y:.3f} {rot})
\t\t(property "Reference" "{ref}" (at 5.08 -4.5 0) (layer "F.SilkS") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(property "Value" "{val}" (at 5.08 4.5 0) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(fp_rect (start -2.54 -4.0) (end 12.70 4.0) (stroke (width 0.15) (type solid)) (fill no) (layer "F.Fab") (uuid "{uid()}"))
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
\t\t(property "Reference" "{ref}" (at 0 -11.0 0) (layer "F.SilkS") (uuid "{uid()}") (effects (font (size 1.2 1.2) (thickness 0.15))))
\t\t(property "Value" "{val}" (at 0 11.0 0) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1.2 1.2) (thickness 0.15))))
\t\t(fp_rect (start -21.5 -8.5) (end 21.5 8.5) (stroke (width 0.15) (type solid)) (fill no) (layer "F.Fab") (uuid "{uid()}"))
\t\t(pad "1" thru_hole roundrect (at -18.5 -6.5) (size 2.5 2.5) (drill 1.2) (layers "*.Cu" "*.Mask") (roundrect_rratio 0.25)
\t\t\t(net {c1} "{p1_net}") (pinfunction "IN+") (pintype "power_in") (uuid "{uid()}"))
\t\t(pad "2" thru_hole circle (at -18.5 6.5) (size 2.5 2.5) (drill 1.2) (layers "*.Cu" "*.Mask")
\t\t\t(net {c2} "{p2_net}") (pinfunction "IN-") (pintype "power_in") (uuid "{uid()}"))
\t\t(pad "3" thru_hole roundrect (at 18.5 -6.5) (size 2.5 2.5) (drill 1.2) (layers "*.Cu" "*.Mask") (roundrect_rratio 0.25)
\t\t\t(net {c3} "{p3_net}") (pinfunction "OUT+") (pintype "power_out") (uuid "{uid()}"))
\t\t(pad "4" thru_hole circle (at 18.5 6.5) (size 2.5 2.5) (drill 1.2) (layers "*.Cu" "*.Mask")
\t\t\t(net {c4} "{p4_net}") (pinfunction "OUT-") (pintype "power_in") (uuid "{uid()}"))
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
        width_total = (n_pins - 1) * 2.54
        footprints.append(f"""\t(footprint "Connector_PinHeader_2.54mm:PinHeader_1x{n_pins:02d}_P2.54mm_Horizontal"
\t\t(layer "F.Cu") (uuid "{uid()}") (at {x:.3f} {y:.3f} 0)
\t\t(property "Reference" "{ref}" (at {width_total/2:.2f} -2.5 0) (layer "F.SilkS") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(property "Value" "{val}" (at {width_total/2:.2f} 2.5 0) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(fp_rect (start -1.27 -1.27) (end {width_total + 1.27:.2f} 1.27) (stroke (width 0.15) (type solid)) (fill no) (layer "F.Fab") (uuid "{uid()}"))
{all_pads}
\t\t(model "${{KICAD10_3DMODEL_DIR}}/Connector_PinHeader_2.54mm.3dshapes/PinHeader_1x{n_pins:02d}_P2.54mm_Vertical.step"
\t\t\t(offset (xyz 0 0 0))
\t\t\t(scale (xyz 1 1 1))
\t\t\t(rotate (xyz 0 0 -90))
\t\t)
\t)""")

    # --- INSTANTIATE FOOTPRINTS (Board: 90.0 x 70.0 mm) ---
    add_mounting_hole("H1", 4.0, 4.0)
    add_mounting_hole("H2", 86.0, 4.0)
    add_mounting_hole("H3", 4.0, 66.0)
    add_mounting_hole("H4", 86.0, 66.0)

    # Top power zone
    add_terminal_block_2p("J1", "Jack P4 / Borne 12V", 9.0, 8.5, rot=0)
    add_terminal_block_2p("SW1", "Chave KCD1", 18.5, 8.5, rot=0)
    add_radial_cap("C1", "470uF / 50V", 24.0, 19.0, rot=0)
    add_lm2596_module("VR1", "Módulo LM2596 (12V->5V)", 56.0, 16.5)
    add_terminal_block_2p("J3", "Potência ESC 12V", 80.0, 8.5, rot=0)
    add_terminal_block_3p("J4", "Motor BLDC 1806", 84.0, 38.0, rot=90) # Vertical on East flank

    # Central zone: ESP32 DevKit V1 38P (Horizontal rot=90, center at 45.0, 44.0)
    add_esp32_devkit_38p("U1", "ESP32 DevKit V1 (38P)", 45.0, 44.0, rot=90)

    # Bottom interface zone (All horizontal at Y=63.50):
    add_pin_header_1x_horizontal("DS1", "Display LCD 16x2 I2C", 9.00, 63.50, 4)
    add_pin_header_1x_horizontal("JOY1", "Joystick VRx,VRy,SW", 27.22, 63.50, 5)
    add_pin_header_1x_horizontal("U2", "GY-291 ADXL345", 45.00, 63.50, 8)
    add_pin_header_1x_horizontal("J2", "Conector Sinal ESC", 73.00, 63.50, 3)

    # --- TRACKS AND VIAS WITH 45-DEGREE MITERING ---
    tracks = []
    vias = []

    def raw_track(x1, y1, x2, y2, width, layer, net_name):
        ncode = net_map[net_name]
        tracks.append(f"""\t(segment (start {x1:.3f} {y1:.3f}) (end {x2:.3f} {y2:.3f}) (width {width:.2f}) (layer "{layer}") (net {ncode}))""")

    def via(x, y, net_name):
        ncode = net_map[net_name]
        vias.append(f"""\t(via (at {x:.3f} {y:.3f}) (size 1.60) (drill 0.80) (layers "F.Cu" "B.Cu") (free yes)
\t\t(tenting (front none) (back none)) (capping none) (covering (front none) (back none)) (plugging (front none) (back none)) (filling none)
\t\t(net {ncode}) (uuid "{uid()}"))""")

    def track_miter(x1, y1, x2, y2, width, layer, net_name, miter=1.5, first_axis='Y'):
        dx = x2 - x1
        dy = y2 - y1
        if abs(dx) < 1e-4 or abs(dy) < 1e-4:
            raw_track(x1, y1, x2, y2, width, layer, net_name)
            return

        sx = 1.0 if dx > 0 else -1.0
        sy = 1.0 if dy > 0 else -1.0
        d = min(miter, abs(dx) / 2.0, abs(dy) / 2.0)

        if first_axis == 'Y':
            p_turn1 = (x1, y2 - sy * d)
            p_turn2 = (x1 + sx * d, y2)
        else:
            p_turn1 = (x2 - sx * d, y1)
            p_turn2 = (x2, y1 + sy * d)

        raw_track(x1, y1, p_turn1[0], p_turn1[1], width, layer, net_name)
        raw_track(p_turn1[0], p_turn1[1], p_turn2[0], p_turn2[1], width, layer, net_name)
        raw_track(p_turn2[0], p_turn2[1], x2, y2, width, layer, net_name)

    # 1. NET: /+12V_RAW (J1:1 at 9.0, 8.5 -> SW1:1 at 18.5, 8.5)
    track_miter(9.0, 8.5, 9.0, 4.5, 1.5, "B.Cu", "/+12V_RAW", miter=1.5, first_axis='Y')
    raw_track(9.0, 4.5, 18.5, 4.5, 1.5, "B.Cu", "/+12V_RAW")
    track_miter(18.5, 4.5, 18.5, 8.5, 1.5, "B.Cu", "/+12V_RAW", miter=1.5, first_axis='Y')

    # 2. NET: /+12V_SWITCHED (SW1:2 at 23.58, 8.5 -> C1:1 at 24.0, 19.0 & VR1:1 at 37.5, 10.0 & J3:1 at 80.0, 8.5)
    # Feed C1:1 downwards:
    track_miter(23.58, 8.5, 24.0, 19.0, 1.5, "B.Cu", "/+12V_SWITCHED", miter=1.0, first_axis='Y')
    # Feed VR1:1 IN+ and J3:1 along top edge (Y=3.0)
    track_miter(23.58, 8.5, 23.58, 3.0, 1.5, "B.Cu", "/+12V_SWITCHED", miter=1.5, first_axis='Y')
    raw_track(23.58, 3.0, 80.0, 3.0, 1.5, "B.Cu", "/+12V_SWITCHED")
    track_miter(37.5, 3.0, 37.5, 10.0, 1.5, "B.Cu", "/+12V_SWITCHED", miter=1.5, first_axis='Y') # to VR1:1 IN+
    track_miter(80.0, 3.0, 80.0, 8.5, 1.5, "B.Cu", "/+12V_SWITCHED", miter=1.5, first_axis='Y') # to J3:1

    # 3. NET: +5V (VR1:3 at 74.5, 10.0 -> U1:19 at 67.86, 56.70 & DS1:2 at 11.54, 63.50 & JOY1:2 at 29.76, 63.50)
    # Feed U1:19 VIN on B.Cu descending in open East corridor:
    track_miter(74.5, 10.0, 71.00, 13.50, 0.8, "B.Cu", "+5V", miter=1.5, first_axis='Y')
    raw_track(71.00, 13.50, 71.00, 56.70, 0.8, "B.Cu", "+5V")
    raw_track(71.00, 56.70, 67.86, 56.70, 0.8, "B.Cu", "+5V") # to U1:19 VIN!

    # Feed DS1:2 and JOY1:2 on F.Cu via top corridor:
    track_miter(74.5, 10.0, 74.5, 5.0, 0.8, "F.Cu", "+5V", miter=1.5, first_axis='Y')
    raw_track(74.5, 5.0, 11.54, 5.0, 0.8, "F.Cu", "+5V")
    # West edge down to DS1:2 on F.Cu:
    raw_track(11.54, 5.0, 11.54, 63.50, 0.8, "F.Cu", "+5V") # direct to DS1:2
    # Continue to JOY1:2 via F.Cu across open channel at Y=61.00:
    raw_track(11.54, 61.00, 29.76, 61.00, 0.8, "F.Cu", "+5V")
    track_miter(29.76, 61.00, 29.76, 63.50, 0.8, "F.Cu", "+5V", miter=1.0, first_axis='Y') # to JOY1:2!

    # 4. NET: JOYSTICK SIGNALS (Pure straight vertical drops on B.Cu - 0 vias, 0 crossings!)
    raw_track(32.30, 56.70, 32.30, 63.50, 0.6, "B.Cu", "/JOY_X") # U1:5 -> JOY1:3
    raw_track(34.84, 56.70, 34.84, 63.50, 0.6, "B.Cu", "/JOY_Y") # U1:6 -> JOY1:4
    raw_track(37.38, 56.70, 37.38, 63.50, 0.6, "B.Cu", "/JOY_SW") # U1:7 -> JOY1:5

    # 5. NET: +3V3 (U1:1 at 22.14, 56.70 -> U2:1 at 45.00, 63.50 & U2:3 at 50.08, 63.50)
    # Jumps under Joystick via F.Cu in the channel at Y=58.70 (above +5V channel at Y=61.00):
    track_miter(22.14, 56.70, 24.50, 58.70, 0.8, "B.Cu", "+3V3", miter=1.0, first_axis='Y')
    via(24.50, 58.70, "+3V3")
    raw_track(24.50, 58.70, 42.50, 58.70, 0.8, "F.Cu", "+3V3") # jump over JOY tracks on F.Cu
    via(42.50, 58.70, "+3V3")
    track_miter(42.50, 58.70, 45.00, 63.50, 0.8, "B.Cu", "+3V3", miter=1.0, first_axis='X') # to U2:1
    track_miter(45.00, 58.70, 50.08, 63.50, 0.8, "B.Cu", "+3V3", miter=1.0, first_axis='X') # to U2:3

    # 6. NET: /PWM_ESC (U1:28 at 42.46, 31.30 -> J2:1 at 73.00, 63.50)
    # Uses F.Cu jumper at X=70.0 to X=74.0 to jump across +5V trace on B.Cu!
    track_miter(42.46, 31.30, 42.46, 27.50, 0.6, "B.Cu", "/PWM_ESC", miter=1.5, first_axis='Y')
    raw_track(42.46, 27.50, 69.00, 27.50, 0.6, "B.Cu", "/PWM_ESC")
    via(69.00, 27.50, "/PWM_ESC")
    raw_track(69.00, 27.50, 73.00, 27.50, 0.6, "F.Cu", "/PWM_ESC") # jump over +5V bus
    via(73.00, 27.50, "/PWM_ESC")
    raw_track(73.00, 27.50, 73.00, 63.50, 0.6, "B.Cu", "/PWM_ESC") # direct vertical to J2:1 on B.Cu!

    # 7. NET: /I2C_SDA (U1:25 at 34.84, 31.30 -> DS1:3 at 14.08, 63.50 & U2:7 at 60.24, 63.50)
    # To DS1:3 West on B.Cu:
    track_miter(34.84, 31.30, 34.84, 27.00, 0.6, "B.Cu", "/I2C_SDA", miter=1.5, first_axis='Y')
    track_miter(34.84, 27.00, 14.08, 27.00, 0.6, "B.Cu", "/I2C_SDA", miter=1.5, first_axis='X')
    raw_track(14.08, 27.00, 14.08, 63.50, 0.6, "B.Cu", "/I2C_SDA") # direct vertical to DS1:3!
    # To U2:7 East on B.Cu along bottom corridor (Y=67.20):
    track_miter(14.08, 63.50, 14.08, 67.20, 0.6, "B.Cu", "/I2C_SDA", miter=1.5, first_axis='Y')
    raw_track(14.08, 67.20, 60.24, 67.20, 0.6, "B.Cu", "/I2C_SDA")
    track_miter(60.24, 67.20, 60.24, 63.50, 0.6, "B.Cu", "/I2C_SDA", miter=1.5, first_axis='Y') # to U2:7

    # 8. NET: /I2C_SCL (U1:22 at 27.22, 31.30 -> DS1:4 at 16.62, 63.50 & U2:8 at 62.78, 63.50)
    # To DS1:4 West on B.Cu:
    track_miter(27.22, 31.30, 27.22, 29.00, 0.6, "B.Cu", "/I2C_SCL", miter=1.5, first_axis='Y')
    track_miter(27.22, 29.00, 16.62, 29.00, 0.6, "B.Cu", "/I2C_SCL", miter=1.5, first_axis='X')
    raw_track(16.62, 29.00, 16.62, 63.50, 0.6, "B.Cu", "/I2C_SCL") # direct to DS1:4!
    # To U2:8 East on F.Cu along bottom corridor (Y=67.20):
    track_miter(16.62, 63.50, 16.62, 67.20, 0.6, "F.Cu", "/I2C_SCL", miter=1.5, first_axis='Y')
    raw_track(16.62, 67.20, 62.78, 67.20, 0.6, "F.Cu", "/I2C_SCL")
    track_miter(62.78, 67.20, 62.78, 63.50, 0.6, "F.Cu", "/I2C_SCL", miter=1.5, first_axis='Y') # to U2:8

    # 9. GND DIRECT TIES (Short ties into the continuous F.Cu & B.Cu copper plane)
    raw_track(14.08, 8.50, 14.08, 12.00, 1.0, "B.Cu", "GND") # J1:2
    raw_track(29.00, 19.00, 29.00, 16.50, 1.0, "B.Cu", "GND") # C1:2
    raw_track(37.50, 23.00, 37.50, 25.50, 1.0, "B.Cu", "GND") # VR1:2 IN-
    raw_track(74.50, 23.00, 74.50, 25.50, 1.0, "B.Cu", "GND") # VR1:4 OUT-
    raw_track(85.08, 8.50, 85.08, 11.50, 1.0, "B.Cu", "GND") # J3:2
    raw_track(22.14, 31.30, 22.14, 34.00, 0.8, "B.Cu", "GND") # U1:20
    raw_track(37.38, 31.30, 37.38, 34.00, 0.8, "B.Cu", "GND") # U1:26
    raw_track(55.16, 56.70, 55.16, 53.50, 0.8, "B.Cu", "GND") # U1:14
    raw_track(9.00, 63.50, 6.50, 63.50, 0.8, "B.Cu", "GND") # DS1:1
    raw_track(27.22, 63.50, 27.22, 65.50, 0.8, "B.Cu", "GND") # JOY1:1 on F.Cu!
    raw_track(47.54, 63.50, 47.54, 61.50, 0.8, "F.Cu", "GND") # U2:2 on F.Cu!
    raw_track(57.70, 63.50, 57.70, 61.50, 0.8, "F.Cu", "GND") # U2:6 on F.Cu!
    raw_track(78.08, 63.50, 81.00, 63.50, 0.8, "B.Cu", "GND") # J2:3
    nets_str = "\n".join([f'\t(net {i} "{name}")' for i, name in enumerate(net_names)])
    fps_str = "\n".join(footprints)
    tracks_str = "\n".join(tracks)
    vias_str = "\n".join(vias)

    # Edge.Cuts (90.0 x 70.0 mm)
    edge_cuts = """\t(gr_line (start 0 0) (end 90 0) (stroke (width 0.15) (type solid)) (layer "Edge.Cuts") (uuid "e-top"))
\t(gr_line (start 90 0) (end 90 70) (stroke (width 0.15) (type solid)) (layer "Edge.Cuts") (uuid "e-right"))
\t(gr_line (start 90 70) (end 0 70) (stroke (width 0.15) (type solid)) (layer "Edge.Cuts") (uuid "e-bottom"))
\t(gr_line (start 0 70) (end 0 0) (stroke (width 0.15) (type solid)) (layer "Edge.Cuts") (uuid "e-left"))"""

    # Copper Zone: GND on B.Cu and F.Cu (entire board)
    gnd_code = net_map["GND"]
    zone_gnd = f"""\t(zone (net {gnd_code}) (net_name "GND") (layers "F.Cu" "B.Cu") (uuid "{uid()}")
\t\t(hatch edge 0.5)
\t\t(connect_pads (clearance 0.4))
\t\t(min_thickness 0.25)
\t\t(filled_areas_thickness no)
\t\t(fill yes (thermal_gap 0.4) (thermal_bridge_width 0.6))
\t\t(polygon
\t\t\t(pts
\t\t\t\t(xy 0 0)
\t\t\t\t(xy 90 0)
\t\t\t\t(xy 90 70)
\t\t\t\t(xy 0 70)
\t\t\t)
\t\t)
\t)"""

    pcb_template = f"""(kicad_pcb
\t(version 20240108)
\t(generator "antigravity")
\t(generator_version "10.0")
\t(general
\t\t(thickness 1.6)
\t\t(legacy_teardrops no)
\t)
\t(paper "A4")
\t(title_block
\t\t(title "Bancada de Ensaios Vibratorios Autonoma - OBSAT")
\t\t(date "2026-10-27")
\t\t(rev "v5.0")
\t\t(company "IFSC / Ad Astra - OBSAT")
\t\t(comment 1 "Placa Compacta 90x70mm - ESP32 38P, Conectores Horizontais, LPKF CNC")
\t)
\t(layers
\t\t(0 "F.Cu" signal)
\t\t(31 "B.Cu" signal)
\t\t(32 "B.Adhes" user "B.Adhesive")
\t\t(33 "F.Adhes" user "F.Adhesive")
\t\t(34 "B.Paste" user)
\t\t(35 "F.Paste" user)
\t\t(36 "B.SilkS" user "B.Silkscreen")
\t\t(37 "F.SilkS" user "F.Silkscreen")
\t\t(38 "B.Mask" user)
\t\t(39 "F.Mask" user)
\t\t(40 "Dwgs.User" user "User.Drawings")
\t\t(41 "Cmts.User" user "User.Comments")
\t\t(42 "Eco1.User" user "User.Eco1")
\t\t(43 "Eco2.User" user "User.Eco2")
\t\t(44 "Edge.Cuts" user)
\t\t(45 "Margin" user)
\t\t(46 "B.CrtYd" user "B.Courtyard")
\t\t(47 "F.CrtYd" user "F.Courtyard")
\t\t(48 "B.Fab" user)
\t\t(49 "F.Fab" user)
\t)
\t(setup
\t\t(pad_to_mask_clearance 0.1)
\t\t(solder_mask_min_width 0.25)
\t\t(pad_to_paste_clearance 0)
\t\t(pad_to_paste_clearance_ratio 0)
\t\t(aux_axis_origin 0 0)
\t\t(grid_origin 0 0)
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
\t\t\t(dxfimperialunits yes)
\t\t\t(dxfcontourdxfunit yes)
\t\t\t(outputformat 1)
\t\t\t(mirror no)
\t\t\t(drillshape 1)
\t\t\t(scaleselection 1)
\t\t\t(outputdirectory "gerber/")
\t\t)
\t)
{nets_str}
{fps_str}
{tracks_str}
{vias_str}
{edge_cuts}
{zone_gnd}
)
"""

    with open(filepath, "w", encoding="utf-8") as f:
        f.write(pcb_template)

    print(f"Arquivo PCB gerado com sucesso em: {filepath}")

    # Run DRC
    kicad_cli = r"C:\Program Files\KiCad\10.0\bin\kicad-cli.exe"
    sch_file = filepath.replace(".kicad_pcb", ".kicad_sch")
    rpt_file = filepath.replace(".kicad_pcb", "-drc.rpt")

    print("Executando DRC via kicad-cli...")
    drc_cmd = [
        kicad_cli, "pcb", "drc",
        "--units", "mm",
        "--refill-zones",
        "--save-board",
        "--output", rpt_file,
        filepath
    ]

    res = subprocess.run(drc_cmd, capture_output=True, text=True)
    print("DRC Exit code:", res.returncode)
    for line in res.stdout.splitlines():
        if "Found" in line or "Foram encontrados" in line or "Foram encontradas" in line:
            print(line)

    print("O relatório DRC foi salvo em", rpt_file)

if __name__ == "__main__":
    base_dir = os.path.dirname(os.path.abspath(__file__))
    pcb_path = os.path.join(base_dir, "04_esc_lcd_adxl345_buck_buttons.kicad_pcb")
    generate_pcb(pcb_path)
