# 📚 Documentação Técnica e Acadêmica

Espaço destinado ao armazenamento e organização dos requisitos normativos, memoriais de cálculo, relatórios acadêmicos do Projeto Integrador e mídias visuais do projeto.

---

## 📂 Estrutura Deste Diretório

```text
docs/
├── requirements/         # Trechos de edital e normas técnicas (Edital OBSAT, especificações CubeSat)
├── calculations/         # Memoriais de cálculo (frequência natural das molas, dimensionamento das massas)
├── reports/              # Entregas parciais e minutas do relatório final do Projeto Integrador (IFSC)
└── media/                # Fotos da bancada física em laboratório, gráficos e vídeos de ensaio
```

---

## 🎯 Aplicação no Fluxo de Desenvolvimento

* **`requirements/`**: Centraliza os requisitos do edital da **Olimpíada Brasileira de Satélites (OBSAT - MCTI/AEB)** que norteiam o projeto: ensaios de 0 a 233 Hz com duração de 60 segundos por eixo.
* **`calculations/`**: Armazena as planilhas analíticas e formulações matemáticas:
  * Rigidez equivalente das 4 molas ($k_{eq} = 4k$).
  * Frequência de ressonância da suspensão ($f_n = \frac{1}{2\pi}\sqrt{\frac{k_{eq}}{m}}$).
  * Força centrífuga gerada pelas massas excêntricas ($F_c = m_{exc} \cdot r \cdot \omega^2$).
* **`reports/`**: Guarda os textos e referências bibliográficas para compilação rápida do relatório final exigido pela banca avaliadora do IFSC.
* **`media/`**: Guarda as fotos e evidências visuais de bancada que valorizam o portfólio no GitHub e ilustram o relatório.
