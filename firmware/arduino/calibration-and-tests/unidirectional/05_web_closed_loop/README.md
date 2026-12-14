# Ensaio 05 (Arquivado): Controlador Web Dual-Core em Malha Fechada

Versão histórica do controlador principal da bancada OBSAT com **malha fechada integrativa** (v3.0) e plataforma Web embarcada.

Este código foi arquivado em `calibration-and-tests/unidirectional/` para referência e testes futuros de realimentação, sendo substituído em [`main_controller`](../../../main_controller/) pela versão oficial validada em bancada com **controle em malha aberta (25% a 40% PWM / 10 a 230 Hz)**.

- **Equivalente PlatformIO:** `firmware/platformio/src/05_web_closed_loop.cpp` (`env:05_web_closed_loop`)
- **Hardware:** Placa V2 (`SDA=26`, `SCL=25`, `ESC=13`, `Joystick VRx=34 / VRy=35 / SW=32`)
