# 📊 Software de Apoio e Análise de Dados

Scripts e ferramentas computacionais em Python desenvolvidos para aquisição de dados via porta serial, telemetria em tempo real e processamento de sinais de vibração.

---

## 📂 Estrutura Deste Diretório

```text
software/
├── data_acquisition/         # Scripts para comunicação com a ESP32 e salvamento de logs
│   ├── serial_logger.py      # Captura contínua de acelerações (X, Y, Z) e tempo para arquivo .CSV
│   └── requirements.txt      # Dependências (pyserial, etc.)
│
└── analysis/                 # Processamento de sinais e geração de gráficos
    └── vibration_fft_analysis.py # Cálculo de Transformada Rápida de Fourier (FFT) e espectro de frequências
```

---

## 🚀 Como Executar

### Pré-requisitos
* Python 3.9+ instalado no sistema.
* Ambiente virtual recomendado (`venv`):
  ```bash
  python -m venv venv
  # No Windows:
  venv\Scripts\activate
  # No Linux/Mac:
  source venv/bin/activate
  ```

### Instalação de Bibliotecas
```bash
pip install pyserial numpy matplotlib scipy
```

---

## 📈 Aplicação no Relatório de Projeto Integrador
Os dados registrados e analisados por estes scripts alimentam diretamente as figuras e tabelas dos ensaios experimentais:
* Validação da frequência de excitação comparada à rotação estimada dos motores.
* Gráfico de espectro de potência (FFT) confirmando a faixa de **0 a 233 Hz**.
* Análise de aceleração RMS ($g_{rms}$) e atenuação da base sísmica.
