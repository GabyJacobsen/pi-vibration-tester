# 📐 Subsistema Mecânico e Estrutural

Documentação e arquivos de engenharia mecânica da **Plataforma de Ensaios Vibratórios Parametrizável** para nanossatélites (*CubeSats*).

---

## 🎯 Requisitos Mecânicos do Projeto

* **Faixa de Frequência de Trabalho:** 0 a 233 Hz (com margem de projeto até 300 Hz).
* **Carga Útil:** Estruturas padrão CubeSat 1U / PocketQub de até **1 kg**.
* **Área da Mesa:** Base útil mínima de $100 \times 100\text{ mm}$ com furações para garras ou adaptadores.
* **Ensaios Multiaxiais Passivos:** Fixação da carga útil por suportes adaptadores angulares a **45°** e **90°**.
* **Isolamento Sísmico de Base:** Suspensão composta por 4 molas helicoidais com frequência natural de isolamento $f_n < 25\text{ Hz}$.

---

## 📂 Estrutura Deste Diretório

```text
mechanical/
├── cad/                  # Arquivos de projeto editáveis nativos (SolidWorks, Fusion 360, Inventor)
├── step/                 # Modelos 3D neutros em formato STEP/STP para intercâmbio e fabricação
├── 3d-printing/          # Modelos para impressão 3D (arquivos .STL / .3MF e orientações de fatiamento)
│   ├── suporte-cubesat-45graus.stl
│   └── suporte-cubesat-90graus.stl
└── drawings/             # Desenhos técnicos 2D em PDF com tolerâncias dimensionais e geométricas
```

---

