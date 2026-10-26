"""
Gerador de Layout KiCad 10 (.kicad_pcb) para Bancada de Ensaios Vibratórios OBSAT v4.0.
Fabricação CNC LPKF (dupla face com rebites manuais).
Dimensões: 100mm x 80mm
Geometria 100% limpa, sem curto-circuitos e sem cruzamentos.
"""

import os
import uuid
import subprocess

PROJECT_DIR = os.path.dirname(os.path.abspath(__file__))
PROJECT_NAME = "04_esc_lcd_adxl345_buck_buttons"
PCB_PATH = os.path.join(PROJECT_DIR, f"{PROJECT_NAME}.kicad_pcb")
DRC_REPORT = os.path.join(PROJECT_DIR, f"{PROJECT_NAME}-drc.rpt")
KICAD_CLI = r"C:\Program Files\KiCad\10.0\bin\kicad-cli.exe"

def uid():
    return str(uuid.uuid4())

def generate_pcb():
    net_map = {
        "": 0,
        "+3V3": 1,
        "+5V": 2,
        "/+12V_RAW": 3,
        "/+12V_SWITCHED": 4,
        "/BLDC_PHASE_A": 5,
        "/BLDC_PHASE_B": 6,
        "/BLDC_PHASE_C": 7,
        "/I2C_SCL": 8,
        "/I2C_SDA": 9,
        "/JOY_SW": 10,
        "/JOY_X": 11,
        "/JOY_Y": 12,
        "/PWM_ESC": 13,
        "GND": 14,
        "unconnected-(J2-Pin_2-Pad2)": 15,
        "unconnected-(U1-EN-Pad1)": 16,
        "unconnected-(U1-GPIO2-Pad27)": 17,
        "unconnected-(U1-GPIO4-Pad26)": 18,
        "unconnected-(U1-GPIO5-Pad23)": 19,
        "unconnected-(U1-GPIO12-Pad12)": 20,
        "unconnected-(U1-GPIO13-Pad13)": 21,
        "unconnected-(U1-GPIO14-Pad11)": 22,
        "unconnected-(U1-GPIO15-Pad28)": 23,
        "unconnected-(U1-GPIO19-Pad21)": 24,
        "unconnected-(U1-GPIO23-Pad16)": 25,
        "unconnected-(U1-GPIO25-Pad8)": 26,
        "unconnected-(U1-GPIO26-Pad9)": 27,
        "unconnected-(U1-GPIO27-Pad10)": 28,
        "unconnected-(U1-GPIO33-Pad7)": 29,
        "unconnected-(U1-RX0/GPIO3-Pad19)": 30,
        "unconnected-(U1-RX2/GPIO16-Pad25)": 31,
        "unconnected-(U1-TX0/GPIO1-Pad18)": 32,
        "unconnected-(U1-TX2/GPIO17-Pad24)": 33,
        "unconnected-(U1-VN/GPIO39-Pad3)": 34,
        "unconnected-(U1-VP/GPIO36-Pad2)": 35,
        "unconnected-(U2-INT1-Pad7)": 36,
        "unconnected-(U2-INT2-Pad8)": 37,
    }

    pin_nets = {
        ("JOY1", "2"): "+3V3",
        ("U1", "30"): "+3V3",
        ("U2", "1"): "+3V3",
        ("U2", "3"): "+3V3",

        ("DS1", "2"): "+5V",
        ("U1", "15"): "+5V",
        ("VR1", "3"): "+5V",

        ("J1", "1"): "/+12V_RAW",
        ("SW1", "1"): "/+12V_RAW",

        ("C1", "1"): "/+12V_SWITCHED",
        ("J3", "1"): "/+12V_SWITCHED",
        ("SW1", "2"): "/+12V_SWITCHED",
        ("VR1", "1"): "/+12V_SWITCHED",

        ("J4", "1"): "/BLDC_PHASE_A",
        ("J4", "2"): "/BLDC_PHASE_B",
        ("J4", "3"): "/BLDC_PHASE_C",

        ("DS1", "4"): "/I2C_SCL",
        ("U1", "17"): "/I2C_SCL",
        ("U2", "6"): "/I2C_SCL",

        ("DS1", "3"): "/I2C_SDA",
        ("U1", "20"): "/I2C_SDA",
        ("U2", "5"): "/I2C_SDA",

        ("JOY1", "5"): "/JOY_SW",
        ("U1", "6"): "/JOY_SW",

        ("JOY1", "3"): "/JOY_X",
        ("U1", "4"): "/JOY_X",

        ("JOY1", "4"): "/JOY_Y",
        ("U1", "5"): "/JOY_Y",

        ("J2", "1"): "/PWM_ESC",
        ("U1", "22"): "/PWM_ESC",

        ("C1", "2"): "GND",
        ("DS1", "1"): "GND",
        ("J1", "2"): "GND",
        ("J2", "3"): "GND",
        ("J3", "2"): "GND",
        ("JOY1", "1"): "GND",
        ("U1", "14"): "GND",
        ("U1", "29"): "GND",
        ("U2", "2"): "GND",
        ("U2", "4"): "GND",
        ("VR1", "2"): "GND",
        ("VR1", "4"): "GND",

        ("J2", "2"): "unconnected-(J2-Pin_2-Pad2)",
        ("U1", "1"): "unconnected-(U1-EN-Pad1)",
        ("U1", "2"): "unconnected-(U1-VP/GPIO36-Pad2)",
        ("U1", "3"): "unconnected-(U1-VN/GPIO39-Pad3)",
        ("U1", "7"): "unconnected-(U1-GPIO33-Pad7)",
        ("U1", "8"): "unconnected-(U1-GPIO25-Pad8)",
        ("U1", "9"): "unconnected-(U1-GPIO26-Pad9)",
        ("U1", "10"): "unconnected-(U1-GPIO27-Pad10)",
        ("U1", "11"): "unconnected-(U1-GPIO14-Pad11)",
        ("U1", "12"): "unconnected-(U1-GPIO12-Pad12)",
        ("U1", "13"): "unconnected-(U1-GPIO13-Pad13)",
        ("U1", "16"): "unconnected-(U1-GPIO23-Pad16)",
        ("U1", "18"): "unconnected-(U1-TX0/GPIO1-Pad18)",
        ("U1", "19"): "unconnected-(U1-RX0/GPIO3-Pad19)",
        ("U1", "21"): "unconnected-(U1-GPIO19-Pad21)",
        ("U1", "23"): "unconnected-(U1-GPIO5-Pad23)",
        ("U1", "24"): "unconnected-(U1-TX2/GPIO17-Pad24)",
        ("U1", "25"): "unconnected-(U1-RX2/GPIO16-Pad25)",
        ("U1", "26"): "unconnected-(U1-GPIO4-Pad26)",
        ("U1", "27"): "unconnected-(U1-GPIO2-Pad27)",
        ("U1", "28"): "unconnected-(U1-GPIO15-Pad28)",
        ("U2", "7"): "unconnected-(U2-INT1-Pad7)",
        ("U2", "8"): "unconnected-(U2-INT2-Pad8)",
    }

    footprints = []

    def add_mounting_hole(ref, x, y):
        # Place reference text towards the center of board to avoid clipping edge
        ref_y_offset = 3.5 if y < 40 else -3.5
        footprints.append(f"""\t(footprint "MountingHole:MountingHole_3.2mm_M3"
\t\t(layer "F.Cu") (uuid "{uid()}") (at {x:.3f} {y:.3f})
\t\t(property "Reference" "{ref}" (at 0 {ref_y_offset:.1f} 0) (layer "F.SilkS") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(property "Value" "MountingHole_3.2mm_M3" (at 0 {-ref_y_offset:.1f} 0) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(attr exclude_from_pos_files exclude_from_bom)
\t\t(pad "" np_thru_hole circle (at 0 0) (size 3.2 3.2) (drill 3.2) (layers "*.Cu" "*.Mask") (uuid "{uid()}"))
\t)""")

    def add_terminal_block_2p(ref, val, x, y, rot=0):
        p1_net_name = pin_nets.get((ref, "1"), "")
        p2_net_name = pin_nets.get((ref, "2"), "")
        footprints.append(f"""\t(footprint "TerminalBlock_Phoenix:TerminalBlock_Phoenix_MKDS-1,5-2-5.08_1x02_P5.08mm_Horizontal"
\t\t(layer "F.Cu") (uuid "{uid()}") (at {x:.3f} {y:.3f} {rot})
\t\t(property "Reference" "{ref}" (at 2.54 -4.5 {rot}) (layer "F.SilkS") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(property "Value" "{val}" (at 2.54 4.5 {rot}) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(fp_rect (start -2.54 -3.5) (end 7.62 3.5) (stroke (width 0.15) (type solid)) (fill no) (layer "F.SilkS") (uuid "{uid()}"))
\t\t(pad "1" thru_hole roundrect (at 0 0 {rot}) (size 2.6 2.6) (drill 1.3) (layers "*.Cu" "*.Mask") (roundrect_rratio 0.25)
\t\t\t(net {net_map.get(p1_net_name, 0)} "{p1_net_name}") (pinfunction "1") (pintype "passive") (uuid "{uid()}"))
\t\t(pad "2" thru_hole circle (at 5.08 0 {rot}) (size 2.6 2.6) (drill 1.3) (layers "*.Cu" "*.Mask")
\t\t\t(net {net_map.get(p2_net_name, 0)} "{p2_net_name}") (pinfunction "2") (pintype "passive") (uuid "{uid()}"))
\t)""")

    def add_terminal_block_3p(ref, val, x, y, rot=0):
        p1_net_name = pin_nets.get((ref, "1"), "")
        p2_net_name = pin_nets.get((ref, "2"), "")
        p3_net_name = pin_nets.get((ref, "3"), "")
        footprints.append(f"""\t(footprint "TerminalBlock_Phoenix:TerminalBlock_Phoenix_MKDS-1,5-3-5.08_1x03_P5.08mm_Horizontal"
\t\t(layer "F.Cu") (uuid "{uid()}") (at {x:.3f} {y:.3f} {rot})
\t\t(property "Reference" "{ref}" (at 5.08 -4.5 {rot}) (layer "F.SilkS") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(property "Value" "{val}" (at 5.08 4.5 {rot}) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(fp_rect (start -2.54 -3.5) (end 12.70 3.5) (stroke (width 0.15) (type solid)) (fill no) (layer "F.SilkS") (uuid "{uid()}"))
\t\t(pad "1" thru_hole roundrect (at 0 0 {rot}) (size 2.6 2.6) (drill 1.3) (layers "*.Cu" "*.Mask") (roundrect_rratio 0.25)
\t\t\t(net {net_map.get(p1_net_name, 0)} "{p1_net_name}") (pinfunction "1") (pintype "passive") (uuid "{uid()}"))
\t\t(pad "2" thru_hole circle (at 5.08 0 {rot}) (size 2.6 2.6) (drill 1.3) (layers "*.Cu" "*.Mask")
\t\t\t(net {net_map.get(p2_net_name, 0)} "{p2_net_name}") (pinfunction "2") (pintype "passive") (uuid "{uid()}"))
\t\t(pad "3" thru_hole circle (at 10.16 0 {rot}) (size 2.6 2.6) (drill 1.3) (layers "*.Cu" "*.Mask")
\t\t\t(net {net_map.get(p3_net_name, 0)} "{p3_net_name}") (pinfunction "3") (pintype "passive") (uuid "{uid()}"))
\t)""")

    def add_radial_cap(ref, val, x, y, rot=0):
        p1_net_name = pin_nets.get((ref, "1"), "")
        p2_net_name = pin_nets.get((ref, "2"), "")
        footprints.append(f"""\t(footprint "Capacitor_THT:CP_Radial_D10.0mm_P5.00mm"
\t\t(layer "F.Cu") (uuid "{uid()}") (at {x:.3f} {y:.3f} {rot})
\t\t(property "Reference" "{ref}" (at 2.5 -3.8 {rot}) (layer "F.SilkS") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(property "Value" "{val}" (at 2.5 5.5 {rot}) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(fp_circle (center 2.5 0) (end 6.5 0) (stroke (width 0.15) (type solid)) (fill no) (layer "F.Fab") (uuid "{uid()}"))
\t\t(pad "1" thru_hole roundrect (at 0 0 {rot}) (size 2.2 2.2) (drill 1.0) (layers "*.Cu" "*.Mask") (roundrect_rratio 0.25)
\t\t\t(net {net_map.get(p1_net_name, 0)} "{p1_net_name}") (pinfunction "1") (pintype "passive") (uuid "{uid()}"))
\t\t(pad "2" thru_hole circle (at 5.0 0 {rot}) (size 2.2 2.2) (drill 1.0) (layers "*.Cu" "*.Mask")
\t\t\t(net {net_map.get(p2_net_name, 0)} "{p2_net_name}") (pinfunction "2") (pintype "passive") (uuid "{uid()}"))
\t)""")

    def add_lm2596_module(ref, val, x, y):
        p1_net_name = pin_nets.get((ref, "1"), "")
        p2_net_name = pin_nets.get((ref, "2"), "")
        p3_net_name = pin_nets.get((ref, "3"), "")
        p4_net_name = pin_nets.get((ref, "4"), "")
        footprints.append(f"""\t(footprint "OBSAT_Footprints:LM2596_StepDown_Module"
\t\t(layer "F.Cu") (uuid "{uid()}") (at {x:.3f} {y:.3f})
\t\t(property "Reference" "{ref}" (at 0 -9.0 0) (layer "F.SilkS") (uuid "{uid()}") (effects (font (size 1.2 1.2) (thickness 0.15))))
\t\t(property "Value" "{val}" (at 0 9.0 0) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1.2 1.2) (thickness 0.15))))
\t\t(fp_rect (start -20.5 -8.0) (end 20.5 8.0) (stroke (width 0.15) (type solid)) (fill no) (layer "F.Fab") (uuid "{uid()}"))
\t\t(pad "1" thru_hole roundrect (at -18.5 -6.5) (size 2.4 2.4) (drill 1.1) (layers "*.Cu" "*.Mask") (roundrect_rratio 0.25)
\t\t\t(net {net_map.get(p1_net_name, 0)} "{p1_net_name}") (pinfunction "IN+") (pintype "power_in") (uuid "{uid()}"))
\t\t(pad "2" thru_hole circle (at -18.5 6.5) (size 2.4 2.4) (drill 1.1) (layers "*.Cu" "*.Mask")
\t\t\t(net {net_map.get(p2_net_name, 0)} "{p2_net_name}") (pinfunction "IN-") (pintype "power_in") (uuid "{uid()}"))
\t\t(pad "3" thru_hole roundrect (at 18.5 -6.5) (size 2.4 2.4) (drill 1.1) (layers "*.Cu" "*.Mask") (roundrect_rratio 0.25)
\t\t\t(net {net_map.get(p3_net_name, 0)} "{p3_net_name}") (pinfunction "OUT+") (pintype "power_out") (uuid "{uid()}"))
\t\t(pad "4" thru_hole circle (at 18.5 6.5) (size 2.4 2.4) (drill 1.1) (layers "*.Cu" "*.Mask")
\t\t\t(net {net_map.get(p4_net_name, 0)} "{p4_net_name}") (pinfunction "OUT-") (pintype "power_in") (uuid "{uid()}"))
\t)""")

    def add_esp32_devkit(ref, val, x, y):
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
            pin_num = str(16 + i)
            py = -17.78 + i * 2.54
            pnet = pin_nets.get((ref, pin_num), "")
            pcode = net_map.get(pnet, 0)
            pad_shape = "roundrect" if i == 14 else "circle"
            pads_str.append(f"""\t\t(pad "{pin_num}" thru_hole {pad_shape} (at 12.70 {py:.2f}) (size 2.0 2.0) (drill 1.0) (layers "*.Cu" "*.Mask") (roundrect_rratio 0.25)
\t\t\t(net {pcode} "{pnet}") (pinfunction "{pin_num}") (pintype "passive") (uuid "{uid()}"))""")

        all_pads = "\n".join(pads_str)
        footprints.append(f"""\t(footprint "OBSAT_Footprints:DOIT_ESP32_DEVKIT_V1_30PIN"
\t\t(layer "F.Cu") (uuid "{uid()}") (at {x:.3f} {y:.3f})
\t\t(property "Reference" "{ref}" (at 0 -20.0 0) (layer "F.SilkS") (uuid "{uid()}") (effects (font (size 1.2 1.2) (thickness 0.15))))
\t\t(property "Value" "{val}" (at 0 20.0 0) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1.2 1.2) (thickness 0.15))))
\t\t(fp_rect (start -14.0 -19.0) (end 14.0 19.0) (stroke (width 0.15) (type solid)) (fill no) (layer "F.Fab") (uuid "{uid()}"))
{all_pads}
\t)""")

    def add_pin_header_1x_vertical(ref, val, x, y, n_pins, rot=0):
        pads_str = []
        for i in range(n_pins):
            pnum = str(i + 1)
            py = i * 2.54
            pnet = pin_nets.get((ref, pnum), "")
            pcode = net_map.get(pnet, 0)
            pad_shape = "roundrect" if i == 0 else "circle"
            pads_str.append(f"""\t\t(pad "{pnum}" thru_hole {pad_shape} (at 0 {py:.2f} {rot}) (size 2.0 2.0) (drill 1.0) (layers "*.Cu" "*.Mask") (roundrect_rratio 0.25)
\t\t\t(net {pcode} "{pnet}") (pinfunction "{pnum}") (pintype "passive") (uuid "{uid()}"))""")
        all_pads = "\n".join(pads_str)
        footprints.append(f"""\t(footprint "Connector_PinHeader_2.54mm:PinHeader_1x{n_pins:02d}_P2.54mm_Vertical"
\t\t(layer "F.Cu") (uuid "{uid()}") (at {x:.3f} {y:.3f} {rot})
\t\t(property "Reference" "{ref}" (at 0 -2.0 {rot}) (layer "F.SilkS") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(property "Value" "{val}" (at 0 {(n_pins-1)*2.54 + 2.0:.2f} {rot}) (layer "F.Fab") (uuid "{uid()}") (effects (font (size 1 1) (thickness 0.15))))
\t\t(fp_rect (start -1.27 -1.27) (end 1.27 {(n_pins-1)*2.54 + 1.27:.2f}) (stroke (width 0.15) (type solid)) (fill no) (layer "F.SilkS") (uuid "{uid()}"))
{all_pads}
\t)""")

    add_mounting_hole("H1", 4.0, 4.0)
    add_mounting_hole("H2", 96.0, 4.0)
    add_mounting_hole("H3", 4.0, 76.0)
    add_mounting_hole("H4", 96.0, 76.0)

    # J1: Jack P4 / Borne 2P: Pin 1 at (13.0, 10.0), Pin 2 at (18.08, 10.0)
    add_terminal_block_2p("J1", "Jack P4 / Borne 12V", 13.0, 10.0, rot=0)

    # SW1: Chave KCD1 2P: Pin 1 at (24.0, 10.0), Pin 2 at (29.08, 10.0)
    add_terminal_block_2p("SW1", "Chave KCD1", 24.0, 10.0, rot=0)

    # C1: Radial Cap 470uF: Pin 1 at (35.0, 10.0), Pin 2 at (40.0, 10.0)
    add_radial_cap("C1", "470uF / 25V", 35.0, 10.0, rot=0)

    # VR1: LM2596 Step-Down Module: Center at (52.0, 18.0)
    add_lm2596_module("VR1", "Módulo LM2596 (12V->5V)", 52.0, 18.0)

    # J3: Borne Potência ESC 2P: Pin 1 at (75.0, 10.0), Pin 2 at (80.08, 10.0)
    add_terminal_block_2p("J3", "Potência ESC 12V", 75.0, 10.0, rot=0)

    # J4: Borne Motor BLDC 3P: Pin 1 at (87.0, 10.0), Pin 2 at (92.08, 10.0), Pin 3 at (97.16, 10.0)
    add_terminal_block_3p("J4", "Motor BLDC 1806", 87.0, 10.0, rot=0)

    # U1: ESP32 DevKit V1: Center at (50.0, 46.0)
    add_esp32_devkit("U1", "ESP32 DevKit V1 (30P)", 50.0, 46.0)

    # DS1 (1x04): Pin 1(GND)=68.0, Pin 2(5V)=70.54, Pin 3(SDA)=73.08, Pin 4(SCL)=75.62
    add_pin_header_1x_vertical("DS1", "Display LCD 16x2 I2C", 18.0, 68.0, 4, rot=0)

    # JOY1 (1x05): Pin 1(GND)=67.0, Pin 2(3V3)=69.54, Pin 3(VRx)=72.08, Pin 4(VRy)=74.62, Pin 5(SW)=77.16
    add_pin_header_1x_vertical("JOY1", "Joystick VRx,VRy,SW", 45.0, 67.0, 5, rot=0)

    # U2 (1x08): Pin 1(3V3)=60.0, Pin 2(GND)=62.54, Pin 3(CS)=65.08, Pin 4(SDO)=67.62, Pin 5(SDA)=70.16, Pin 6(SCL)=72.70
    add_pin_header_1x_vertical("U2", "GY-291 ADXL345", 72.0, 60.0, 8, rot=0)

    # J2 (1x03): Pin 1(PWM)=55.0, Pin 2(NC)=57.54, Pin 3(GND)=60.08
    add_pin_header_1x_vertical("J2", "Conector Sinal ESC", 92.0, 55.0, 3, rot=0)

    tracks = []
    vias = []

    def track(x1, y1, x2, y2, width, layer, net_name):
        ncode = net_map[net_name]
        tracks.append(f"""\t(segment (start {x1:.3f} {y1:.3f}) (end {x2:.3f} {y2:.3f}) (width {width:.2f}) (layer "{layer}") (net {ncode}))""")

    def via(x, y, net_name):
        ncode = net_map[net_name]
        vias.append(f"""\t(via (at {x:.3f} {y:.3f}) (size 1.60) (drill 0.80) (layers "F.Cu" "B.Cu") (free yes)
\t\t(tenting (front none) (back none)) (capping none) (covering (front none) (back none)) (plugging (front none) (back none)) (filling none)
\t\t(net {ncode}) (uuid "{uid()}"))""")

    # 1. NET: /+12V_RAW (J1:1 -> SW1:1)
    track(13.0, 10.0, 13.0, 6.0, 1.5, "B.Cu", "/+12V_RAW")
    track(13.0, 6.0, 24.0, 6.0, 1.5, "B.Cu", "/+12V_RAW")
    track(24.0, 6.0, 24.0, 10.0, 1.5, "B.Cu", "/+12V_RAW")

    # 2. NET: /+12V_SWITCHED (SW1:2 -> C1:1 -> VR1:1 -> J3:1)
    track(29.08, 10.0, 35.0, 10.0, 1.5, "B.Cu", "/+12V_SWITCHED")
    track(35.0, 10.0, 33.5, 10.0, 1.5, "B.Cu", "/+12V_SWITCHED")
    track(33.5, 10.0, 33.5, 11.5, 1.5, "B.Cu", "/+12V_SWITCHED")
    track(35.0, 10.0, 35.0, 3.5, 1.5, "B.Cu", "/+12V_SWITCHED")
    track(35.0, 3.5, 75.0, 3.5, 1.5, "B.Cu", "/+12V_SWITCHED")
    track(75.0, 3.5, 75.0, 10.0, 1.5, "B.Cu", "/+12V_SWITCHED")

    # 3. NET: +5V (VR1:3 -> U1:15 & DS1:2)
    # North route on F.Cu at Y=20.0, away from all ICs and modules
    track(70.5, 11.5, 70.5, 16.0, 0.8, "B.Cu", "+5V")
    track(70.5, 16.0, 74.5, 16.0, 0.8, "B.Cu", "+5V")
    via(74.5, 16.0, "+5V")
    track(74.5, 16.0, 74.5, 20.0, 0.8, "F.Cu", "+5V")
    track(74.5, 20.0, 22.0, 20.0, 0.8, "F.Cu", "+5V")
    track(22.0, 20.0, 22.0, 63.78, 0.8, "F.Cu", "+5V")
    track(22.0, 63.78, 37.3, 63.78, 0.8, "F.Cu", "+5V") # to U1:15 VIN
    track(22.0, 63.78, 22.0, 70.54, 0.8, "F.Cu", "+5V")
    track(22.0, 70.54, 18.0, 70.54, 0.8, "F.Cu", "+5V") # to DS1:2 VCC

    # 4. NET: +3V3 (U1:30 -> JOY1:2, U2:1, U2:3)
    track(62.7, 63.78, 62.7, 66.5, 0.8, "B.Cu", "+3V3")
    # To JOY1:2:
    track(62.7, 66.5, 50.0, 66.5, 0.8, "B.Cu", "+3V3")
    track(50.0, 66.5, 50.0, 69.54, 0.8, "B.Cu", "+3V3")
    track(50.0, 69.54, 45.0, 69.54, 0.8, "B.Cu", "+3V3")
    # To U2:3 at (72.0, 65.08):
    track(62.7, 63.78, 68.0, 63.78, 0.8, "B.Cu", "+3V3")
    track(68.0, 63.78, 68.0, 65.08, 0.8, "B.Cu", "+3V3")
    track(68.0, 65.08, 72.0, 65.08, 0.8, "B.Cu", "+3V3")
    # To U2:1 at (72.0, 60.00) via F.Cu jumper around pin 2 (GND):
    track(72.0, 65.08, 76.0, 65.08, 0.8, "F.Cu", "+3V3")
    track(76.0, 65.08, 76.0, 60.00, 0.8, "F.Cu", "+3V3")
    track(76.0, 60.00, 72.0, 60.00, 0.8, "F.Cu", "+3V3")

    # 5. NET: /PWM_ESC (U1:22 -> J2:1)
    track(62.7, 43.46, 64.5, 43.46, 0.6, "B.Cu", "/PWM_ESC")
    via(64.5, 43.46, "/PWM_ESC")
    track(64.5, 43.46, 79.5, 43.46, 0.6, "F.Cu", "/PWM_ESC")
    via(79.5, 43.46, "/PWM_ESC")
    track(79.5, 43.46, 92.0, 43.46, 0.6, "B.Cu", "/PWM_ESC")
    track(92.0, 43.46, 92.0, 55.0, 0.6, "B.Cu", "/PWM_ESC")

    # 6. NET: /I2C_SCL (U1:17 -> DS1:4 & U2:6)
    track(62.7, 30.76, 84.5, 30.76, 0.6, "B.Cu", "/I2C_SCL")
    # To U2:6 at (72.0, 72.70):
    track(76.5, 30.76, 76.5, 72.70, 0.6, "B.Cu", "/I2C_SCL")
    track(76.5, 72.70, 72.0, 72.70, 0.6, "B.Cu", "/I2C_SCL")
    # To DS1:4 at (18.0, 75.62) via F.Cu:
    via(84.5, 30.76, "/I2C_SCL")
    track(84.5, 30.76, 84.5, 5.5, 0.6, "F.Cu", "/I2C_SCL")
    track(84.5, 5.5, 8.0, 5.5, 0.6, "F.Cu", "/I2C_SCL")
    via(8.0, 5.5, "/I2C_SCL")
    track(8.0, 5.5, 8.0, 75.62, 0.6, "B.Cu", "/I2C_SCL")
    track(8.0, 75.62, 18.0, 75.62, 0.6, "B.Cu", "/I2C_SCL")

    # 7. NET: /I2C_SDA (U1:20 -> DS1:3 & U2:5)
    track(62.7, 38.38, 64.5, 38.38, 0.6, "B.Cu", "/I2C_SDA")
    via(64.5, 38.38, "/I2C_SDA")
    track(64.5, 38.38, 82.5, 38.38, 0.6, "F.Cu", "/I2C_SDA")
    # To U2:5 at (72.0, 70.16) on F.Cu:
    track(82.5, 38.38, 82.5, 70.16, 0.6, "F.Cu", "/I2C_SDA")
    track(82.5, 70.16, 72.0, 70.16, 0.6, "F.Cu", "/I2C_SDA")
    # To DS1:3 at (18.0, 73.08) via north corridor (parallel to SCL, zero crossings!):
    track(82.5, 38.38, 82.5, 7.5, 0.6, "F.Cu", "/I2C_SDA")
    track(82.5, 7.5, 10.0, 7.5, 0.6, "F.Cu", "/I2C_SDA")
    via(10.0, 7.5, "/I2C_SDA")
    track(10.0, 7.5, 10.0, 73.08, 0.6, "B.Cu", "/I2C_SDA")
    track(10.0, 73.08, 18.0, 73.08, 0.6, "B.Cu", "/I2C_SDA")

    # 8. JOYSTICK SIGNALS (U1:4, U1:5, U1:6 -> JOY1:3, JOY1:4, JOY1:5)
    # /JOY_X (U1:4 at 37.3, 35.84 -> JOY1:3 at 45.0, 72.08)
    track(37.3, 35.84, 35.5, 35.84, 0.6, "B.Cu", "/JOY_X")
    track(35.5, 35.84, 35.5, 72.08, 0.6, "B.Cu", "/JOY_X")
    track(35.5, 72.08, 45.0, 72.08, 0.6, "B.Cu", "/JOY_X")

    # /JOY_Y (U1:5 at 37.3, 38.38 -> JOY1:4 at 45.0, 74.62)
    track(37.3, 38.38, 42.0, 38.38, 0.6, "B.Cu", "/JOY_Y")
    via(42.0, 38.38, "/JOY_Y")
    track(42.0, 38.38, 31.5, 38.38, 0.6, "F.Cu", "/JOY_Y")
    via(31.5, 38.38, "/JOY_Y")
    track(31.5, 38.38, 31.5, 74.62, 0.6, "B.Cu", "/JOY_Y")
    track(31.5, 74.62, 45.0, 74.62, 0.6, "B.Cu", "/JOY_Y")

    # /JOY_SW (U1:6 at 37.3, 40.92 -> JOY1:5 at 45.0, 77.16)
    track(37.3, 40.92, 42.0, 40.92, 0.6, "B.Cu", "/JOY_SW")
    via(42.0, 40.92, "/JOY_SW")
    track(42.0, 40.92, 28.0, 40.92, 0.6, "F.Cu", "/JOY_SW")
    via(28.0, 40.92, "/JOY_SW")
    track(28.0, 40.92, 28.0, 77.16, 0.6, "B.Cu", "/JOY_SW")
    track(28.0, 77.16, 45.0, 77.16, 0.6, "B.Cu", "/JOY_SW")

    # 9. GND DIRECT TIES (To guarantee 100% connectivity to copper fill zone)
    track(18.08, 10.0, 18.08, 16.0, 1.0, "B.Cu", "GND")
    track(18.08, 16.0, 24.5, 16.0, 1.0, "B.Cu", "GND")
    track(24.5, 16.0, 24.5, 24.5, 1.0, "B.Cu", "GND")
    track(24.5, 24.5, 33.5, 24.5, 1.0, "B.Cu", "GND")

    # Direct tie for U1 Pad 14 (37.3, 61.24) and Pad 29 (62.7, 61.24) into zone:
    track(37.3, 61.24, 40.0, 61.24, 0.8, "B.Cu", "GND")
    track(62.7, 61.24, 60.0, 61.24, 0.8, "B.Cu", "GND")

    # Direct tie for JOY1 Pad 1 (45.0, 67.0) to eliminate starved thermal:
    track(45.0, 67.0, 45.0, 64.0, 0.8, "B.Cu", "GND")

    all_tracks = "\n".join(tracks)
    all_vias = "\n".join(vias)
    all_fps = "\n".join(footprints)

    edge_cuts = f"""\t(gr_line (start 0 0) (end 100 0) (stroke (width 0.1) (type solid)) (layer "Edge.Cuts") (uuid "{uid()}"))
\t(gr_line (start 100 0) (end 100 80) (stroke (width 0.1) (type solid)) (layer "Edge.Cuts") (uuid "{uid()}"))
\t(gr_line (start 100 80) (end 0 80) (stroke (width 0.1) (type solid)) (layer "Edge.Cuts") (uuid "{uid()}"))
\t(gr_line (start 0 80) (end 0 0) (stroke (width 0.1) (type solid)) (layer "Edge.Cuts") (uuid "{uid()}"))"""

    zone_gnd = f"""\t(zone
\t\t(net 14)
\t\t(net_name "GND")
\t\t(layer "B.Cu")
\t\t(uuid "{uid()}")
\t\t(hatch edge 0.5)
\t\t(connect_pads (clearance 0.4))
\t\t(min_thickness 0.25)
\t\t(filled_areas_thickness no)
\t\t(fill yes
\t\t\t(thermal_gap 0.4)
\t\t\t(thermal_bridge_width 0.6)
\t\t)
\t\t(polygon
\t\t\t(pts
\t\t\t\t(xy -2.0 -2.0) (xy 102.0 -2.0) (xy 102.0 82.0) (xy -2.0 82.0)
\t\t\t)
\t\t)
\t)"""

    nets_decl = []
    for name, code in sorted(net_map.items(), key=lambda x: x[1]):
        nets_decl.append(f'\t(net {code} "{name}")')
    all_nets = "\n".join(nets_decl)

    pcb_content = f"""(kicad_pcb
\t(version 20241229)
\t(generator "pcbnew")
\t(generator_version "10.0")
\t(general
\t\t(thickness 1.6)
\t\t(legacy_teardrops no)
\t)
\t(paper "A4")
\t(layers
\t\t(0 "F.Cu" signal "top_cu")
\t\t(2 "B.Cu" signal "bottom_cu")
\t\t(9 "F.Adhes" user "F.Adhesive")
\t\t(11 "B.Adhes" user "B.Adhesive")
\t\t(13 "F.Paste" user)
\t\t(15 "B.Paste" user)
\t\t(5 "F.SilkS" user "F.Silkscreen")
\t\t(7 "B.SilkS" user "B.Silkscreen")
\t\t(1 "F.Mask" user)
\t\t(3 "B.Mask" user)
\t\t(17 "Dwgs.User" user "User.Drawings")
\t\t(19 "Cmts.User" user "User.Comments")
\t\t(21 "Eco1.User" user "User.Eco1")
\t\t(23 "Eco2.User" user "User.Eco2")
\t\t(25 "Edge.Cuts" user)
\t\t(27 "Margin" user)
\t\t(31 "F.CrtYd" user "F.Courtyard")
\t\t(29 "B.CrtYd" user "B.Courtyard")
\t\t(35 "F.Fab" user)
\t\t(33 "B.Fab" user)
\t)
\t(setup
\t\t(stackup
\t\t\t(layer "F.Cu" (type "copper") (thickness 0.035))
\t\t\t(layer "dielectric 1" (type "core") (thickness 1.51) (material "FR4") (epsilon_r 4.5) (loss_tangent 0.02))
\t\t\t(layer "B.Cu" (type "copper") (thickness 0.035))
\t\t\t(copper_finish "None")
\t\t\t(dielectric_constraints no)
\t\t)
\t\t(pad_to_mask_clearance 0)
\t\t(allow_soldermask_bridges_in_footprints no)
\t\t(tenting front back)
\t\t(pcbplotparams
\t\t\t(layerselection 0x00000000_00000000_00000000_000000a5)
\t\t\t(plot_on_all_layers_selection 0x00000000_00000000_00000000_00000000)
\t\t\t(disableapertmacros no)
\t\t\t(usegerberextensions yes)
\t\t\t(usegerberattributes yes)
\t\t\t(usegerberadvancedattributes yes)
\t\t\t(creategerberjobfile yes)
\t\t\t(svgprecision 6)
\t\t\t(plotframeref no)
\t\t\t(mode 1)
\t\t\t(useauxorigin no)
\t\t\t(plot_black_and_white no)
\t\t\t(outputformat 1)
\t\t\t(mirror no)
\t\t\t(drillshape 0)
\t\t\t(scaleselection 1)
\t\t\t(outputdirectory "gerbers/")
\t\t)
\t)
{all_nets}
{edge_cuts}
{all_fps}
{all_tracks}
{all_vias}
{zone_gnd}
)
"""
    with open(PCB_PATH, "w", encoding="utf-8") as f:
        f.write(pcb_content)
    print(f"Arquivo PCB gerado com sucesso em: {PCB_PATH}")

    print("Preenchendo zonas de cobre e executando DRC via kicad-cli...")
    cmd = [
        KICAD_CLI, "pcb", "drc",
        "--refill-zones",
        "--save-board",
        "--severity-all",
        "--output", DRC_REPORT,
        PCB_PATH
    ]
    res = subprocess.run(cmd, capture_output=True, text=True)
    print(f"DRC Exit code: {res.returncode}")
    print(res.stdout)
    if res.stderr:
        print(f"DRC Stderr: {res.stderr}")

if __name__ == "__main__":
    generate_pcb()
