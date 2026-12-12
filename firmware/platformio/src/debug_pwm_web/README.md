# Debug PWM em Malha Aberta via Interface Web (`debug_pwm_web`)

Firmware de teste e caracterização da bancada vibratória em **malha aberta** (sem realimentação), baseado no hardware da **Placa V2** (`05_main_web_controller.cpp`).

## Objetivo
Permitir controlar o **PWM da ESC em tempo real** pelo PC ou celular (sem cabo USB conectado à ESP32), acompanhar a **frequência medida pelo acelerômetro ADXL345** e, ao final do teste:
- Visualizar o **gráfico de relação PWM × Frequência** (com curva média, pontos brutos, regressão linear e evolução no tempo);
- Baixar o arquivo **`.CSV`** (`tempo_s,pwm_us,pwm_pct,frequencia_hz,acel_x_g,acel_y_g,acel_z_g,ponto_marcado`) diretamente no PC ou celular.

## Como Compilar e Gravar (PlatformIO)
No VS Code, selecione o ambiente **`env:debug_pwm_web`** ou execute no terminal:
```bash
pio run -e debug_pwm_web -t upload
```

## Como Usar (Sem Cabo USB)
1. Ligue a bancada e aguarde ~3,5 segundos para o armamento da ESC (`1000 µs`).
2. No PC ou celular, conecte à rede Wi-Fi **`Bancada-OBSAT`** (senha: `12345678`).
3. Abra o navegador em **`http://192.168.4.1/debug`** (ou `http://bancada.local/debug`).
4. Clique em **Iniciar Teste (Gravar)**, varie o PWM pelo slider, botões `±5/10/25/50 µs` ou valor exato (`µs` / `%`).
   - Opcionalmente, clique em **Marcar Ponto Estável** quando a frequência estabilizar em cada patamar.
   - O botão físico do joystick (`GPIO 32`) e o botão vermelho **E-STOP** na tela cortam o motor imediatamente para `1000 µs`.
5. Ao concluir, clique em **Finalizar Teste (Parar Motor)** e escolha **Visualizar Gráfico (PWM × Hz)** ou **Baixar CSV**.
