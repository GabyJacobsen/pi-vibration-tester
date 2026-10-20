# 🔄 Ensaio 01: Controle de ESC Bidirecional (Modo 3D / Ré)

Documentação do ensaio de bancada para motores brushless utilizando drivers ESC configurados em modo bidirecional (ex.: firmwares BLHeli-3D, drivers automotivos/náuticos ou drivers reversíveis).

---

## 📌 Visão Geral

* **Arquivo principal:** `01_esc_bidirectional.ino`
* **Microcontrolador Alvo:** ESP32-WROOM-32 (ESP32 DevKit V1)
* **Frequência de Pulso ESC:** 50 Hz (período de 20 ms)
* **Ponto Neutro (Motor Parado):** 1500 µs
* **Faixa de Trabalho do Pulso:**
  * **1000 µs:** Rotação máxima reversa (Ré / 100%)
  * **1500 µs:** Neutro (Parado / 0%)
  * **2000 µs:** Rotação máxima direta (Frente / 100%)
* **Pino de Saída PWM:** GPIO 18 (ligado ao pino de sinal dos ESCs)
* **Taxa Serial:** 115200 baud

---

## ⚡ Comportamento e Armamento

ESCs bidirecionais exigem que o sinal enviado na inicialização seja o de **neutro (1500 µs)**. Caso recebam 1000 µs no boot, podem entrar em modo de programação ou permanecer em alarme sonoro contínuo.

### Sequência de Armamento
1. A ESP32 inicia gerando exatamente 1500 µs na GPIO 18.
2. É emitido o aviso no Monitor Serial para alimentar a fonte de 12 V.
3. Aguarda-se 4 segundos para os bipes de reconhecimento do neutro.
4. O ESC confirma o travamento em ponto morto e libera o acionamento.

---

## 🎮 Comandos do Monitor Serial (115200 baud)

| Comando | Ação |
| :--- | :--- |
| `+` ou `=` | Aumenta o pulso em +20 µs (aceleração para frente) |
| `-` ou `_` | Reduz o pulso em -20 µs |
| `0` a `100` | Aplica rampa para frente de 0% (1500 µs) a 100% (2000 µs) |
| `1000` a `2000` | Envia o pulso exato em microssegundos (ex: `1580`) |
| `s`, `S` ou `ESPAÇO` | **PARADA DE EMERGÊNCIA**: Força imediatamente o neutro em 1500 µs |
