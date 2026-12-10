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

## 📋 Arquivos do Sketch (`main_controller`)

Versão Arduino IDE equivalente ao [`05_main_web_controller.cpp`](../../platformio/src/05_main_web_controller.cpp) do PlatformIO:
```text
firmware/arduino/main_controller/
├── main_controller.ino   # Sketch principal (Core 1: FSM LCD, Joystick, ADXL345 1 kHz, ESC PWM)
├── vibration_control.h   # FFT Radix-2 em tempo real (256 pts) + Controlador 2-DOF + Slew-Rate Limiter
├── vibration_buffers.h   # Gravação em RAM de série temporal e janela 1 kHz p/ FFT
├── web_server.h          # Core 0: Wi-Fi AP+STA, Captive Portal DNS, mDNS, API REST (Mailbox)
└── web_page.h            # Interface SPA embarcada
```
> ⚠️ **Lembrete Arduino IDE:** Abra o arquivo [`main_controller.ino`](./main_controller.ino) dentro da pasta `main_controller/` (requer as bibliotecas `ESP32Servo` e `LiquidCrystal_I2C`).
