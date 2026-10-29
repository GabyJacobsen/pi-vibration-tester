"""
Gera o Diagrama Visual de Fiação e Conexões Externas (Wiring Diagram)
sobrepondo os blocos dos módulos externos, pinagens e cabos coloridos
ao redor da placa renderizada em 3D.
"""
import os
import math
from PIL import Image, ImageDraw, ImageFont

def generate_wiring_diagram():
    base_dir = os.path.dirname(os.path.abspath(__file__))
    top_img_path = os.path.join(base_dir, "render_3d_top.png")
    out_img_path = os.path.join(base_dir, "wiring_diagram.png")

    pcb_img = Image.open(top_img_path).convert("RGBA")

    # Dimensões da tela estendida para colocar os módulos em volta
    canvas_w = 2800
    canvas_h = 2000
    canvas = Image.new("RGBA", (canvas_w, canvas_h), (26, 29, 36, 255)) # Fundo grafite escuro técnico elegante

    # Posicionamento da PCB no centro
    # BBox da PCB dentro de render_3d_top: (379, 131, 1525, 933) -> Largura 1146, Altura 802
    # Recortar a PCB com margem suave
    pcb_crop = pcb_img.crop((375, 125, 1530, 938))
    pw, ph = pcb_crop.size

    pcb_x = (canvas_w - pw) // 2  # ~822
    pcb_y = (canvas_h - ph) // 2  # ~593

    # Função para converter coordenadas mm da PCB (0..100, 0..70) para pixels do canvas
    # X_mm: 0 -> pcb_x + 4, 100 -> pcb_x + pw - 4
    # Y_mm: 0 -> pcb_y + 6, 70 -> pcb_y + ph - 5
    def mm_to_canvas(x_mm, y_mm):
        cx = pcb_x + 4 + (x_mm / 100.0) * (pw - 8)
        cy = pcb_y + 6 + (y_mm / 70.0) * (ph - 11)
        return int(cx), int(cy)

    # Cola a placa
    canvas.paste(pcb_crop, (pcb_x, pcb_y), pcb_crop)

    # Cria draw context com antialiasing
    draw = ImageDraw.Draw(canvas)

    # Fontes
    try:
        font_title = ImageFont.truetype("arialbd.ttf", 46)
        font_sub = ImageFont.truetype("arial.ttf", 26)
        font_box_title = ImageFont.truetype("arialbd.ttf", 24)
        font_pin = ImageFont.truetype("arialbd.ttf", 18)
        font_note = ImageFont.truetype("ariali.ttf", 20)
    except:
        font_title = ImageFont.load_default()
        font_sub = font_title
        font_box_title = font_title
        font_pin = font_title
        font_note = font_title

    # Título do Diagrama
    draw.text((60, 50), "BANCADA DE ENSAIOS OBSAT - DIAGRAMA VISUAL DE LIGAÇÃO E CHICOTES", fill=(255, 255, 255, 255), font=font_title)
    draw.text((60, 110), "Mapeamento completo de chicotes entre os periféricos da caixa (painel/chassi) e os bornes/conectores da placa", fill=(180, 190, 205, 255), font=font_sub)

    # Função auxiliar para desenhar caixas de módulos externos
    def draw_module_box(x, y, w, h, title, subtitle, pins, border_color=(70, 130, 180)):
        # Sombra
        draw.rounded_rectangle([x+4, y+4, x+w+4, y+h+4], radius=12, fill=(15, 18, 24, 180))
        # Caixa principal
        draw.rounded_rectangle([x, y, x+w, y+h], radius=12, fill=(38, 44, 56, 255), outline=border_color, width=3)
        # Barra de título
        draw.rounded_rectangle([x, y, x+w, y+45], radius=12, fill=(48, 56, 72, 255))
        draw.rectangle([x, y+25, x+w, y+45], fill=(48, 56, 72, 255)) # quadrado embaixo do header
        draw.text((x+15, y+10), title, fill=(255, 255, 255), font=font_box_title)
        if subtitle:
            draw.text((x+15, y+48), subtitle, fill=(160, 175, 195), font=font_note)

        pin_coords = {}
        for p_name, px, py, p_col in pins:
            # Bolinha do pino
            draw.ellipse([px-7, py-7, px+7, py+7], fill=p_col, outline=(255, 255, 255), width=2)
            # Texto do pino
            if px < x + w/2:
                draw.text((px+14, py-9), p_name, fill=(240, 240, 240), font=font_pin)
            else:
                try:
                    tb = font_pin.getbbox(p_name)
                    tw = tb[2] - tb[0]
                except:
                    tw = len(p_name) * 10
                draw.text((px - tw - 14, py-9), p_name, fill=(240, 240, 240), font=font_pin)
            pin_coords[p_name] = (px, py)
        return pin_coords

    # Função para desenhar fios curvos suaves estilo chicote industrial
    def draw_wire(start_pt, end_pt, color, wire_width=5, mid_ctrl_offset=(0, 0)):
        x1, y1 = start_pt
        x2, y2 = end_pt

        # Ponto de controle Bézier para curva natural de fio flexível
        mx = (x1 + x2) / 2 + mid_ctrl_offset[0]
        my = (y1 + y2) / 2 + mid_ctrl_offset[1]

        points = []
        steps = 40
        for i in range(steps + 1):
            t = i / steps
            # Bézier quadrático
            bx = (1 - t)**2 * x1 + 2 * (1 - t) * t * mx + t**2 * x2
            by = (1 - t)**2 * y1 + 2 * (1 - t) * t * my + t**2 * y2
            points.append((bx, by))

        # Efeito de relevo / sombra no fio
        shadow_pts = [(p[0]+2, p[1]+2) for p in points]
        draw.line(shadow_pts, fill=(10, 10, 10, 160), width=wire_width + 2)
        draw.line(points, fill=color, width=wire_width)

        # Ilhas de conexão nas pontas
        draw.ellipse([x1-4, y1-4, x1+4, y1+4], fill=color, outline=(255, 255, 255), width=1)
        draw.ellipse([x2-4, y2-4, x2+4, y2+4], fill=color, outline=(255, 255, 255), width=1)

    # =========================================================================
    # DEFINIÇÃO DOS MÓDULOS EXTERNOS AO REDOR DA PLACA
    # =========================================================================

    # 1. JACK P4 FÊMEA (Alimentação 12V da Bancada) - Canto Noroeste
    p4_x, p4_y = 100, 220
    pins_p4 = [
        ("PINO (+12V)", p4_x + 280, p4_y + 90, (235, 50, 50)),
        ("CARCAÇA (GND)", p4_x + 280, p4_y + 130, (30, 30, 30))
    ]
    p4_coords = draw_module_box(p4_x, p4_y, 300, 180, "JACK P4 5.5x2.1mm", "Entrada Fonte 12V DC", pins_p4, (220, 80, 80))

    # 2. CHAVE GERAL ROCKER KCD1 - Topo Centro-Oeste
    sw_x, sw_y = 480, 220
    pins_sw = [
        ("ENTRADA (IN)", sw_x + 260, sw_y + 90, (235, 50, 50)),
        ("SAÍDA (OUT)", sw_x + 260, sw_y + 130, (255, 140, 0))
    ]
    sw_coords = draw_module_box(sw_x, sw_y, 280, 180, "CHAVE GERAL KCD1", "Interruptor Liga/Desliga", pins_sw, (255, 140, 0))

    # 3. ESC BRUSHLESS 30A - Centro-Leste
    esc_x, esc_y = 2050, 360
    pins_esc = [
        ("ESC 12V (+)", esc_x + 20, esc_y + 90, (235, 50, 50)),
        ("ESC GND (-)", esc_x + 20, esc_y + 130, (30, 30, 30)),
        ("ESC PWM", esc_x + 20, esc_y + 175, (255, 215, 0)),
        ("ESC GND-S", esc_x + 20, esc_y + 215, (30, 30, 30)),
        ("FASE U", esc_x + 330, esc_y + 90, (50, 150, 255)),
        ("FASE V", esc_x + 330, esc_y + 135, (255, 200, 50)),
        ("FASE W", esc_x + 330, esc_y + 180, (50, 205, 50)),
    ]
    esc_coords = draw_module_box(esc_x, esc_y, 350, 260, "ESC 30A (SPEED CONTROLLER)", "Controle de Potência", pins_esc, (50, 150, 255))

    # 3b. MOTOR BLDC 1806 - Extremo Leste
    motor_x, motor_y = 2460, 360
    pins_motor = [
        ("FASE U (A)", motor_x + 20, motor_y + 90, (50, 150, 255)),
        ("FASE V (B)", motor_x + 20, motor_y + 135, (255, 200, 50)),
        ("FASE W (C)", motor_x + 20, motor_y + 180, (50, 205, 50)),
    ]
    motor_coords = draw_module_box(motor_x, motor_y, 290, 260, "MOTOR BLDC 1806", "Base Vibratória OBSAT", pins_motor, (0, 200, 180))

    # 4. DISPLAY LCD 16x2 I2C - Sudoeste (Inferior Esquerdo)
    lcd_x, lcd_y = 120, 1500
    pins_lcd = [
        ("GND", lcd_x + 360, lcd_y + 85, (30, 30, 30)),
        ("VCC (+5V)", lcd_x + 360, lcd_y + 120, (235, 50, 50)),
        ("SDA", lcd_x + 360, lcd_y + 155, (30, 144, 255)),
        ("SCL", lcd_x + 360, lcd_y + 190, (255, 215, 0)),
    ]
    lcd_coords = draw_module_box(lcd_x, lcd_y, 380, 230, "DISPLAY LCD 16x2 I2C", "Módulo Backlight / I2C", pins_lcd, (30, 144, 255))

    # 5. JOYSTICK ANALÓGICO 2-EIXOS + BOTÃO - Sul Centro
    joy_x, joy_y = 700, 1500
    pins_joy = [
        ("GND", joy_x + 360, joy_y + 85, (30, 30, 30)),
        ("+5V / 3V3", joy_x + 360, joy_y + 120, (255, 100, 100)),
        ("VRx (ADC)", joy_x + 360, joy_y + 155, (0, 200, 150)),
        ("VRy (ADC)", joy_x + 360, joy_y + 190, (150, 100, 255)),
        ("SW (Botão)", joy_x + 360, joy_y + 225, (255, 140, 0)),
    ]
    joy_coords = draw_module_box(joy_x, joy_y, 380, 260, "JOYSTICK ANALÓGICO", "Controle de Frequência/Menu", pins_joy, (0, 200, 150))

    # 6. ACELERÔMETRO ADXL345 (GY-291) - Sudeste
    adxl_x, adxl_y = 1450, 1500
    pins_adxl = [
        ("VCC (3V3)", adxl_x + 360, adxl_y + 85, (255, 100, 100)),
        ("GND", adxl_x + 360, adxl_y + 120, (30, 30, 30)),
        ("CS", adxl_x + 360, adxl_y + 155, (160, 160, 160)),
        ("SDO", adxl_x + 360, adxl_y + 190, (160, 160, 160)),
        ("SDA", adxl_x + 360, adxl_y + 225, (30, 144, 255)),
        ("SCL", adxl_x + 360, adxl_y + 260, (255, 215, 0)),
    ]
    adxl_coords = draw_module_box(adxl_x, adxl_y, 380, 300, "SENSOR GY-291 (ADXL345)", "Acelerômetro Triaxial I2C", pins_adxl, (255, 105, 180))

    # =========================================================================
    # LIGAÇÕES DOS FIOS (BÉZIER WIRING)
    # =========================================================================

    # Cores padronizadas
    C_RED = (235, 45, 45)
    C_BLACK = (20, 20, 20)
    C_ORANGE = (255, 140, 0)
    C_YELLOW = (255, 215, 0)
    C_BLUE = (30, 144, 255)
    C_GREEN = (40, 200, 80)
    C_PURPLE = (160, 90, 240)
    C_CYAN = (0, 210, 210)
    C_WHITE = (220, 220, 220)

    # 1. JACK P4 -> BORNE J1 (X=16.08, Y=8.50)
    j1_p1 = mm_to_canvas(16.08, 8.50) # +12V
    j1_p2 = mm_to_canvas(11.00, 8.50) # GND
    draw_wire(p4_coords["PINO (+12V)"], j1_p1, C_RED, 6, mid_ctrl_offset=(-40, -60))
    draw_wire(p4_coords["CARCAÇA (GND)"], j1_p2, C_BLACK, 6, mid_ctrl_offset=(-60, -40))

    # 2. CHAVE KCD1 -> BORNE SW1 (X=27.08, Y=8.50)
    sw1_p1 = mm_to_canvas(27.08, 8.50) # IN (+12V_RAW)
    sw1_p2 = mm_to_canvas(22.00, 8.50) # OUT (+12V_SWITCHED)
    draw_wire(sw_coords["ENTRADA (IN)"], sw1_p1, C_RED, 6, mid_ctrl_offset=(-20, -50))
    draw_wire(sw_coords["SAÍDA (OUT)"], sw1_p2, C_ORANGE, 6, mid_ctrl_offset=(-30, -70))

    # 3. ESC 30A -> BORNE J3 (Alimentação 12V em X=94.50, Y=16.58 e Y=11.50)
    j3_p1 = mm_to_canvas(94.50, 16.58) # +12V_SWITCHED
    j3_p2 = mm_to_canvas(94.50, 11.50) # GND
    draw_wire(esc_coords["ESC 12V (+)"], j3_p1, C_RED, 7, mid_ctrl_offset=(-40, -20))
    draw_wire(esc_coords["ESC GND (-)"], j3_p2, C_BLACK, 7, mid_ctrl_offset=(-30, -30))

    # ESC SINAL PWM -> CONECTOR J2 (X=80.00, 85.08 em Y=63.50)
    j2_pwm = mm_to_canvas(80.00, 63.50) # Pino 1 PWM
    j2_gnd = mm_to_canvas(85.08, 63.50) # Pino 3 GND
    draw_wire(esc_coords["ESC PWM"], j2_pwm, C_YELLOW, 5, mid_ctrl_offset=(-20, 80))
    draw_wire(esc_coords["ESC GND-S"], j2_gnd, C_BLACK, 5, mid_ctrl_offset=(0, 110))

    # FASES DO MOTOR BLDC (Conexão direta ESC -> Motor 1806, externa à PCB)
    draw_wire(esc_coords["FASE U"], motor_coords["FASE U (A)"], C_BLUE, 6, mid_ctrl_offset=(0, -10))
    draw_wire(esc_coords["FASE V"], motor_coords["FASE V (B)"], C_YELLOW, 6, mid_ctrl_offset=(0, 0))
    draw_wire(esc_coords["FASE W"], motor_coords["FASE W (C)"], C_GREEN, 6, mid_ctrl_offset=(0, 10))

    # 4. DISPLAY LCD -> CONECTOR DS1 (X=11.50, 14.04, 16.58, 19.12 em Y=63.50)
    ds1_gnd = mm_to_canvas(11.50, 63.50)
    ds1_vcc = mm_to_canvas(14.04, 63.50)
    ds1_sda = mm_to_canvas(16.58, 63.50)
    ds1_scl = mm_to_canvas(19.12, 63.50)
    draw_wire(lcd_coords["GND"], ds1_gnd, C_BLACK, 5, mid_ctrl_offset=(-40, 80))
    draw_wire(lcd_coords["VCC (+5V)"], ds1_vcc, C_RED, 5, mid_ctrl_offset=(-20, 100))
    draw_wire(lcd_coords["SDA"], ds1_sda, C_BLUE, 5, mid_ctrl_offset=(0, 120))
    draw_wire(lcd_coords["SCL"], ds1_scl, C_YELLOW, 5, mid_ctrl_offset=(20, 140))

    # 5. JOYSTICK -> CONECTOR JOY1 (X=31.22, 33.76, 36.30, 38.84, 41.38 em Y=63.50)
    joy_gnd = mm_to_canvas(31.22, 63.50)
    joy_vcc = mm_to_canvas(33.76, 63.50)
    joy_vrx = mm_to_canvas(36.30, 63.50)
    joy_vry = mm_to_canvas(38.84, 63.50)
    joy_sw  = mm_to_canvas(41.38, 63.50)
    draw_wire(joy_coords["GND"], joy_gnd, C_BLACK, 5, mid_ctrl_offset=(-30, 70))
    draw_wire(joy_coords["+5V / 3V3"], joy_vcc, C_RED, 5, mid_ctrl_offset=(-15, 90))
    draw_wire(joy_coords["VRx (ADC)"], joy_vrx, C_CYAN, 5, mid_ctrl_offset=(0, 110))
    draw_wire(joy_coords["VRy (ADC)"], joy_vry, C_PURPLE, 5, mid_ctrl_offset=(15, 130))
    draw_wire(joy_coords["SW (Botão)"], joy_sw, C_ORANGE, 5, mid_ctrl_offset=(30, 150))

    # 6. ADXL345 -> CONECTOR U2 (X=51.50, 54.04, 61.66, 64.20 em Y=63.50)
    adxl_vcc = mm_to_canvas(51.50, 63.50)
    adxl_gnd = mm_to_canvas(54.04, 63.50)
    adxl_sda = mm_to_canvas(61.66, 63.50)
    adxl_scl = mm_to_canvas(64.20, 63.50)
    draw_wire(adxl_coords["VCC (3V3)"], adxl_vcc, C_RED, 5, mid_ctrl_offset=(-40, 100))
    draw_wire(adxl_coords["GND"], adxl_gnd, C_BLACK, 5, mid_ctrl_offset=(-20, 120))
    draw_wire(adxl_coords["SDA"], adxl_sda, C_BLUE, 5, mid_ctrl_offset=(20, 140))
    draw_wire(adxl_coords["SCL"], adxl_scl, C_YELLOW, 5, mid_ctrl_offset=(40, 160))

    # =========================================================================
    # LEGENDA E NOTAS TÉCNICAS NO RODAPÉ
    # =========================================================================
    legend_x, legend_y = 1950, 1520
    draw.rounded_rectangle([legend_x, legend_y, legend_x+780, legend_y+360], radius=12, fill=(38, 44, 56, 255), outline=(100, 120, 150), width=2)
    draw.text((legend_x+25, legend_y+20), "PADRÃO DE CORES DOS CHICOTES (CONVENÇÃO)", fill=(255, 255, 255), font=font_box_title)

    color_items = [
        ("VERMELHO", C_RED, "Alimentação Positiva (+12V / +5V / +3V3)"),
        ("PRETO", (80, 80, 80), "Referência / Terra (GND Comum)"),
        ("LARANJA", C_ORANGE, "+12V Chaveado (Após Chave Geral) e Botão SW"),
        ("AMARELO", C_YELLOW, "Barramento I2C Clock (SCL) e Sinal PWM ESC"),
        ("AZUL", C_BLUE, "Barramento I2C Dados (SDA) e Fase Motor A"),
        ("CIANO / ROXO", C_CYAN, "Sinais Analógicos ADC Joystick (VRx / VRy)"),
    ]

    for idx, (cname, cval, cdesc) in enumerate(color_items):
        cy = legend_y + 70 + idx * 45
        draw.ellipse([legend_x+25, cy, legend_x+55, cy+30], fill=cval, outline=(255, 255, 255), width=2)
        draw.text((legend_x+70, cy+4), f"{cname}:", fill=(255, 255, 255), font=font_pin)
        draw.text((legend_x+220, cy+4), cdesc, fill=(190, 205, 220), font=font_sub)

    # Salva imagem final
    canvas.save(out_img_path, "PNG", quality=95)
    print(f"Diagrama de fiação gerado com sucesso em: {out_img_path}")

if __name__ == "__main__":
    generate_wiring_diagram()
