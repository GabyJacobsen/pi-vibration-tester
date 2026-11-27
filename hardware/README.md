# ⚡ Subsistema Elétrico e Eletrônico

Documentação dos circuitos de potência, condicionamento de sinais, placas de circuito impresso (PCB) e esquemáticos da **Plataforma de Ensaios Vibratórios**.

---

## 📂 Estrutura Deste Diretório

```text
hardware/
├── boards/                                              # Projetos e placas KiCad versionados incrementalmente
│   ├── 01_esc_adxl345/                                  # Circuito com sensor acelerômetro ADXL345 (I2C GPIO 21/22)
│   ├── 02_esc_lcd_adxl345/                              # Circuito com ADXL345 e Display LCD 16x2 I2C compartilhado
│   ├── 03_esc_lcd_adxl345_buck/                         # Bancada autônoma com regulador Buck LM2596 (12V para 5V)
│   ├── 04_esc_lcd_adxl345_buck_buttons/                 # Bancada autônoma completa com Chave KCD1 e Joystick IHM
│   ├── 05_esc_lcd_adxl345_buck_buttons_single/          # Versão face simples (CNC LPKF) para ESP32 38 pinos
│   ├── 06_esc_lcd_adxl345_buck_buttons_single_v2/       # Versão face simples v2 otimizada (1 jumper, GPIO 13)
│   ├── 07_esc_lcd_adxl345_buck_buttons_single_v2_30p/   # Adaptação face simples para ESP32 30 pinos
│   ├── 08_esc_lcd_adxl345_buck_buttons_single_v2_30p_s/ # Versão compacta 30 pinos (Opção A, 0 jumpers)
│   ├── 09_esc_lcd_adxl345_buck_buttons_single_v2_30p_s2/# Versão compacta 30 pinos em duas colunas (Opção B)
│   └── main_controller/                                 # Diretório reservado para consolidação final
└── schematics/                                          # Esquemáticos consolidados exportados em PDF (01 a 09)
```

> 💡 **Convenção de Projetos no KiCad:**  
> Cada subpasta dentro de `boards/` mantém seu próprio projeto unificado (`.kicad_pro`, `.kicad_sch` e `.kicad_pcb` com o mesmo nome base). Isso assegura sincronização nativa de trilhas e componentes (via tecla `F8`), anotações consistentes e rastreabilidade independente de cada fase de desenvolvimento.

---

## 🔌 Arquitetura Elétrica e Conexões Críticas

```text
 [ Fonte 12V / 10A-15A ]
    (+) Vermelho ───────────► Fios GROSSOS Vermelhos dos 2x ESCs
    (-) Preto    ───────────► Fios GROSSOS Pretos dos 2x ESCs  ═══► [ GND do ESP32 ]
                                   │
                                   ▼
 [ ESP32-WROOM ]             [ ESCs 1 e 2 ] ═══════════ (3 Fases) ════► [ 2x Motores BLDC ]
    GND          ───────────► Fios FINOS Pretos/Marrons (GND)
    GPIO 18      ───────────► Fios FINOS Brancos/Amarelos (Sinal PWM paralelo)
   (NÃO LIGAR)                Fio FINO Vermelho do ESC 2 ─────────────► [ISOLADO COM FITA]
```

### ⚠️ Regras Mandatórias de Segurança Elétrica
1. **GND Comum Obrigatório:** O GND da fonte de 12 V deve estar firmemente conectado ao GND da ESP32 para manter o mesmo potencial de referência do sinal PWM.
2. **Eliminação de Conflito de Reguladores BEC (5 V):**
   * Ao alimentar a ESP32 via USB durante o desenvolvimento, **mantenha os fios finos vermelhos de ambos os ESCs isolados**.
   * Em operação autônoma alimentada pelos ESCs, utilize o fio de 5 V de **apenas um dos ESCs** ligado ao pino `VIN` da ESP32. Dois reguladores lineares de 5 V ligados em paralelo entram em disputa de tensão e sofrem queima térmica.
3. **Contra-Rotação dos Motores:** Para que o Motor 2 gire no sentido oposto ao Motor 1 (garantindo o cancelamento de forças laterais $F_x$), inverta **duas das três fases** entre o ESC 2 e o motor. Nunca inverta a polaridade de entrada da fonte de 12 V.
4. **Botão de Emergência (E-Stop):** Deve seccionar fisicamente a linha positiva de 12 V antes dos ESCs para interrupção imediata em caso de ressonância perigosa.
