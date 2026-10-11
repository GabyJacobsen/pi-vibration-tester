# ⚡ Subsistema Elétrico e Eletrônico

Documentação dos circuitos de potência, condicionamento de sinais, placas de circuito impresso (PCB) e esquemáticos da **Plataforma de Ensaios Vibratórios**.

---

## 📂 Estrutura Deste Diretório

```text
hardware/
├── schematics/           # Diagramas esquemáticos gerais em PDF ou imagens de alta resolução
├── wiring/               # Diagramas de chicote elétrico de bancada e conexões físicas
└── pcb/                  # Projeto da placa de circuito impresso (KiCad / EasyEDA)
    ├── gerber/           # Arquivos de fabricação industrial (.zip com arquivos Gerber RS-274X)
    └── bom/              # Lista de materiais elétricos (Bill of Materials - BOM.csv)
```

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
