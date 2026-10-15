#include <Wire.h>
#include <ESP32Servo.h>

// Endereço e registradores do ADXL345
#define ADXL345_ADDR          0x53
#define ADXL345_BW_RATE       0x2C
#define ADXL345_POWER_CTL     0x2D
#define ADXL345_DATA_FORMAT   0x31
#define ADXL345_DATAX0        0x32

// Constantes de controle do ESC
const int ESC_PIN = 18;
const int NEUTRAL_PULSE = 1500;
const int MAX_FORWARD   = 2000;
const int MAX_REVERSE   = 1000;

Servo esc;
int pulsoAtual = NEUTRAL_PULSE;

// Variáveis para cálculo de vibração
unsigned long ultimoTempoAmostra = 0;
unsigned long ultimoPrint = 0;
unsigned long tempoInicioJanela = 0;

float zMax = -50.0;
float zMin = 50.0;
int cruzamentosZero = 0;
float zAnterior = 0.0;
float mediaMovelZ = 0.0;

// Escreve um byte em um registrador do ADXL345
void writeRegister(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(ADXL345_ADDR);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

void setup() {
  Serial.begin(115200);
  delay(1500);

  Serial.println("\n==============================================");
  Serial.println("  BANCADA 233Hz - ADXL345 GY-291 + ESC       ");
  Serial.println("==============================================");

  // Inicializa I2C a 400 kHz na ESP32 (SDA=21, SCL=22)
  Wire.begin(21, 22);
  Wire.setClock(400000);

  // Configuração do ADXL345
  writeRegister(ADXL345_POWER_CTL, 0x08);     // Habilita modo de medição
  writeRegister(ADXL345_DATA_FORMAT, 0x0B);   // Escala +/-16g, modo FULL_RES (3.9 mg/LSB)
  writeRegister(ADXL345_BW_RATE, 0x0E);       // Taxa de amostragem ODR = 1600 Hz

  // Inicializa PWM do ESC
  ESP32PWM::allocateTimer(0);
  esc.setPeriodHertz(50);
  esc.attach(ESC_PIN, MAX_REVERSE, MAX_FORWARD);

  Serial.println("[STATUS] Enviando sinal de Neutro (1500 us) ao ESC...");
  esc.writeMicroseconds(NEUTRAL_PULSE);
  delay(3500); // Aguarda confirmação de inicialização do ESC

  Serial.println("[OK] Sistema pronto! Digite a % do acelerador ou use +/-.");
  tempoInicioJanela = millis();
}

void loop() {
  // 1. Controle do ESC via Monitor Serial
  if (Serial.available() > 0) {
    char c = Serial.read();

    if (c == '+' || c == '=') {
      pulsoAtual = constrain(pulsoAtual + 20, 1000, 2000);
      esc.writeMicroseconds(pulsoAtual);
    } 
    else if (c == '-' || c == '_') {
      pulsoAtual = constrain(pulsoAtual - 20, 1000, 2000);
      esc.writeMicroseconds(pulsoAtual);
    } 
    else if (c == 's' || c == 'S' || c == ' ') {
      pulsoAtual = NEUTRAL_PULSE;
      esc.writeMicroseconds(pulsoAtual);
      Serial.println("\n[PARADA DE EMERGENCIA] Motor em neutro (1500 us)!");
    } 
    else if (isDigit(c)) {
      String input = String(c) + Serial.readStringUntil('\n');
      int valor = input.toInt();
      if (valor >= 0 && valor <= 100) {
        pulsoAtual = map(valor, 0, 100, NEUTRAL_PULSE, MAX_FORWARD);
        esc.writeMicroseconds(pulsoAtual);
      }
    }
  }

  // 2. Amostragem do Acelerômetro a cada 1 ms (1000 Hz)
  if (micros() - ultimoTempoAmostra >= 1000) {
    ultimoTempoAmostra = micros();

    Wire.beginTransmission(ADXL345_ADDR);
    Wire.write(ADXL345_DATAX0);
    Wire.endTransmission(false);
    Wire.requestFrom((uint8_t)ADXL345_ADDR, (uint8_t)6);

    if (Wire.available() >= 6) {
      int16_t xRaw = Wire.read() | (Wire.read() << 8);
      int16_t yRaw = Wire.read() | (Wire.read() << 8);
      int16_t zRaw = Wire.read() | (Wire.read() << 8);

      // Conversão para gravidades (g): 0.0039 g por LSB em FULL_RES
      float zG = zRaw * 0.00390625;

      // Filtro passa-baixas para extrair o componente DC (gravidade / inclinação)
      mediaMovelZ = (mediaMovelZ * 0.99) + (zG * 0.01);
      float zAC = zG - mediaMovelZ; // Sinal puramente dinâmico (oscilação vertical)

      if (zAC > zMax) zMax = zAC;
      if (zAC < zMin) zMin = zAC;

      // Detecção de cruzamento por zero para estimar a frequência
      if ((zAnterior < 0.0 && zAC >= 0.0) || (zAnterior > 0.0 && zAC <= 0.0)) {
        cruzamentosZero++;
      }
      zAnterior = zAC;
    }
  }

  // 3. Exibição periódica no Monitor Serial (a cada 500 ms)
  if (millis() - ultimoPrint >= 500) {
    unsigned long duracaoMs = millis() - tempoInicioJanela;
    
    // Cada ciclo senoidal completo possui 2 cruzamentos por zero
    float freqHz = ((float)cruzamentosZero / 2.0) / (duracaoMs / 1000.0);
    float amplitudePicoG = (zMax - zMin) / 2.0;

    int pct = map(pulsoAtual, NEUTRAL_PULSE, MAX_FORWARD, 0, 100);

    Serial.print("PWM: "); Serial.print(pulsoAtual);
    Serial.print(" us ("); Serial.print(pct);
    Serial.print("%) | Freq: "); Serial.print(freqHz, 1);
    Serial.print(" Hz | Acel. Pico: "); Serial.print(amplitudePicoG, 2);
    Serial.println(" g");

    // Reseta métricas da janela
    zMax = -50.0;
    zMin = 50.0;
    cruzamentosZero = 0;
    tempoInicioJanela = millis();
    ultimoPrint = millis();
  }
}
