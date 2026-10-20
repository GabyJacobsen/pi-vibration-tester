# 🔄 Ensaio 02: ESC Bidirecional com Telemetria ADXL345

A integração do acelerômetro digital (ADXL345) ao circuito atual da ESP32 com ESC e motor BLDC 1806 é realizada via barramento I2C, mantendo a rotina de controle via serial e adicionando a amostragem em alta velocidade para extrair a frequência e a amplitude de oscilação.

O módulo **GY-291 (ADXL345)** é conectado à ESP32 por meio do barramento I2C, integrando a leitura de aceleração de alta taxa ao circuito já montado com o ESC e o motor BLDC.

**O código foi estruturado especificamente para a ESC BIDIRECIONAL.**

---

### 1. Esquema de Ligação do Circuito

O módulo GY-291 possui pinos de seleção de modo e endereço que precisam de atenção para operar em I2C com endereço `0x53`:

```text
 [ ESP32-WROOM ]                   [ Módulo GY-291 (ADXL345) ]
    3V3          ────────────────►  VCC
    GND          ────────────────►  GND
    GPIO 21      ────────────────►  SDA
    GPIO 22      ────────────────►  SCL
    3V3          ────────────────►  CS   (Mantém o módulo em modo I2C)
    GND          ────────────────►  SDO  (Define o endereço I2C como 0x53)

 [ Conexões da ESC mantidas do teste anterior: ]
    GPIO 18      ────────────────►  Fio fino Amarelo/Branco (Sinal PWM)
    GND          ────────────────►  Fio fino Preto/Marrom (GND de sinal)
    (Isolado)    ────────────────   Fio fino Vermelho da ESC (BEC 5V cortado/isolado)
    Fonte 12V    ────────────────►  Cabos grossos da ESC (Vermelho no +, Preto no -)

```

* **Pino CS no 3V3:** No GY-291, o pino `CS` em nível alto (3,3 V) desativa o modo SPI e força o módulo a operar exclusivamente em I2C.
* **Pino SDO no GND:** Define o endereço físico do I2C em `0x53` (se ficasse no 3V3, o endereço seria `0x1D`).
* **Fixação do Sensor:** Fixe a placa rigidamente na base da mesa oscilatória. O eixo vertical principal de vibração na mesa corresponde ao eixo **Z** do ADXL345.

---

### 2. Parâmetros de Amostragem e Leitura
* Taxa de Aquisição: Para captar vibrações de 233 Hz com fidelidade geométrica sem efeito de aliasing, o sensor é configurado para amostragem mínima de 1 kHz (intervalos de 1 ms).
* Cálculo da Amplitude: Calculada a partir da aceleração de pico no eixo vertical ($A = (Z_{\max} - Z_{\min}) / 2$), expressa diretamente em $g$.
* Identificação da Frequência: Estimada pela contagem de tempo entre cruzamentos de zero ou picos sucessivos da onda senoidal de aceleração no tempo ($f = 1 / \Delta t$).

### 3. Configurações de Amostragem do ADXL345

Para captar oscilações mecânicas de **233 Hz** com rigor matemático (Teorema de Nyquist), a taxa de amostragem deve ser de no mínimo 1 kHz.

* **Taxa de Dados do Sensor (ODR):** O registrador `BW_RATE` (0x2C) é configurado para **1600 Hz** (código `0x0E`).
* **Escala de Medição:** O registrador `DATA_FORMAT` (0x31) é colocado em **±16g Full Resolution**, o que confere uma sensibilidade constante de aproximadamente $3{,}9\text{ mg/LSB}$ (256 LSB/g).
* **I2C Fast Mode:** O barramento da ESP32 roda em **400 kHz**, gastando menos de 200 µs por leitura dos 6 bytes dos eixos.

### 4. Código Completo (Arduino IDE)
O código  utiliza a biblioteca nativa Wire.h para comunicação de alta velocidade com o ADXL345 (sem dependências de bibliotecas de terceiros para o sensor), mantendo a biblioteca ESP32Servo para comandar a rotação do motor via Monitor Serial.

### 5. Dicas de Operação no Monitor Serial

1. Abra o monitor em **115200 baud**.
2. Com o motor em repouso (0%), a leitura de frequência indicará valores próximos de 0 Hz e amplitude de ruído residual (em torno de 0,02 a 0,05 g).
3. Ao enviar valores gradativos (ex.: `10`, `30`, `50`), observe o aumento linear da frequência medida.
4. Ao atingir a faixa de **65% a 75%** no código, a frequência medida deve estabilizar próxima de **233 Hz**.

### Checklist
- [ ] Instale a biblioteca Adafruit MPU6050 (junto com Adafruit Unified Sensor) pelo Gerenciador de Bibliotecas da Arduino IDE.
