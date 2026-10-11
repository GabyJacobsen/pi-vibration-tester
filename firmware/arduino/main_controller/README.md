# 🎛️ Firmware Principal da Bancada Vibratória (`main_controller`)

Este diretório é reservado para o **firmware final integrado** da bancada vibratória para ensaios de nanossatélites da equipe **Ad Astra (IFSC / OBSAT)**.

---

## 🎯 Objetivo Deste Módulo

Diferente dos testes pontuais presentes em `calibration-and-tests/`, este código integrará todos os subsistemas da bancada:
1. **Controle de Rotação em Malha Fechada:** Geração do sinal PWM com correção ativa de frequência.
2. **Varredura Senoidal (*Sine Sweep*):** Rotina automática de varredura controlada de **0 a 233 Hz** durante 60 segundos (atendendo ao tempo e envelope do edital OBSAT).
3. **Aquisição MEMS em Tempo Real:** Leitura via I2C do acelerômetro digital (MPU6050 ou ADXL345) fixado na mesa para cálculo de amplitude vibratória ($g$) e pico de ressonância.
4. **Telemetria Serial Padronizada:** Emissão contínua de pacotes de dados (tempo, frequência atual, aceleração nos eixos X/Y/Z) para o software de telemetria e gráficos em Python (`software/data_acquisition/`).
5. **Protocolo de Segurança Ativo:** Parada de emergência por software e por interrupção de hardware (botão E-Stop).

---

## 📋 Regra de Nomenclatura para Arduino IDE

Assim que for criado o sketch integrado, salve o arquivo principal como:
```text
firmware/arduino/main_controller/main_controller.ino
```
> ⚠️ **Lembrete Arduino IDE:** O arquivo deve manter rigorosamente o mesmo nome da pasta (`main_controller.ino` dentro de `main_controller/`) para garantir abertura imediata com duplo clique.
