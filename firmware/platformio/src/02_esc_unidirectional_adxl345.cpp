/**
 * ==============================================================================
 * @file    02_esc_unidirectional_adxl345.cpp
 * @brief   Firmware de Controle de Bancada Vibratória - Ensaio 02 (PlatformIO)
 * @version 1.0.0 (Ensaio 02: ESC Unidirecional + ADXL345 via I2C)
 * @target  ESP32-WROOM-32 (ESP32 Dev Module)
 * 
 * NOTA DE VERSÃO:
 * Este código corresponde ao ensaio de bancada com medição de vibração:
 * - Modo de Controle: ESC Unidirecional convencional (SimonK / BLHeli aero)
 * - Faixa de Pulso: 1000 us (0% / Repouso) a 2000 us (100% / ~14.000 RPM a 233 Hz)
 * - Sensor Inercial: ADXL345 via I2C (SDA=21, SCL=22) a 400 kHz, ODR 1600 Hz
 * - Algoritmo: Zero-crossing com histerese (0.15g) e filtro passa-baixas para cálculo
 *   em tempo real da frequência dominante (Hz) e amplitude de pico (g).
 * - Código equivalente na Arduino IDE:
 *   firmware/arduino/calibration-and-tests/unidirectional/02_esc_unidirectional_adxl345/02_esc_unidirectional_adxl345.ino
 * ==============================================================================
 */

#include <Arduino.h>
#include <Wire.h>
#include <ESP32Servo.h>

// Registradores do ADXL345
#define ADXL345_ADDR          0x53
#define ADXL345_BW_RATE       0x2C
#define ADXL345_POWER_CTL     0x2D
#define ADXL345_DATA_FORMAT   0x31
#define ADXL345_DATAX0        0x32

// Constantes de controle da ESC Unidirecional
const int ESC_PIN   = 13;       // GPIO ligado ao sinal PWM da ESC (GPIO 13 / Pino 15 na placa)
const int MIN_PULSE = 1000;     // 1000 us = Motor parado (0%)
const int MAX_PULSE = 2000;     // 2000 us = Rotação máxima (100%)

Servo esc;
int pulsoAtual = MIN_PULSE;

// Variáveis para cálculo de vibração
unsigned long ultimoTempoAmostra = 0;
unsigned long ultimoPrint = 0;
unsigned long tempoInicioJanela = 0;

float zMax = -50.0;
float zMin = 50.0;
int cruzamentosZero = 0;
int estadoSinal = 0;            // -1 = negativo, +1 = positivo (histerese)
float mediaMovelZ = 0.0;

// Protótipos de funções
void writeRegister(uint8_t reg, uint8_t val);
void exibirMenu();

// Escreve um byte no registrador do ADXL345
void writeRegister(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(ADXL345_ADDR);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

void setup() {
  Serial.begin(115200);
  delay(1500);

  Serial.println("\n==================================================");
  Serial.println("   BANCADA 233Hz - ADXL345 + ESC UNIDIRECIONAL    ");
  Serial.println("==================================================");

  // 1. Inicializa I2C a 400 kHz na ESP32 (SDA=21, SCL=22)
  Wire.begin(21, 22);
  Wire.setClock(400000);

  // Configuração do ADXL345
  writeRegister(ADXL345_POWER_CTL, 0x08);     // Habilita modo de medição
  writeRegister(ADXL345_DATA_FORMAT, 0x0B);   // Escala +/-16g, modo FULL_RES (3.9 mg/LSB)
  writeRegister(ADXL345_BW_RATE, 0x0E);       // Taxa de amostragem interna ODR = 1600 Hz

  // 2. Inicializa o PWM do ESC (50 Hz)
  ESP32PWM::allocateTimer(0);
  esc.setPeriodHertz(50);
  esc.attach(ESC_PIN, MIN_PULSE, MAX_PULSE);

  // ROTINA DE ARMAMENTO (ARMING SEQUENCE)
  Serial.println("[STATUS] Enviando 1000 us (0% acelerador) para armar o ESC...");
  esc.writeMicroseconds(MIN_PULSE);
  
  Serial.println("[AVISO] Ligue a fonte de 12V agora, caso ainda esteja desligada.");
  Serial.println("[STATUS] Aguardando os bipes de confirmacao do ESC...");
  delay(3500); // Tempo necessário para o ESC reconhecer o repouso e armar

  Serial.println("[OK] ESC UNIDIRECIONAL ARMADO E PRONTO!");
  exibirMenu();
  tempoInicioJanela = millis();
}

void loop() {
  // 1. Controle do ESC via Monitor Serial
  if (Serial.available() > 0) {
    char c = Serial.read();

    if (c == '+' || c == '=') {
      pulsoAtual = constrain(pulsoAtual + 25, MIN_PULSE, MAX_PULSE);
      esc.writeMicroseconds(pulsoAtual);
    } 
    else if (c == '-' || c == '_') {
      pulsoAtual = constrain(pulsoAtual - 25, MIN_PULSE, MAX_PULSE);
      esc.writeMicroseconds(pulsoAtual);
    } 
    else if (c == 's' || c == 'S' || c == ' ') {
      pulsoAtual = MIN_PULSE;
      esc.writeMicroseconds(pulsoAtual);
      Serial.println("\n[PARADA DE EMERGENCIA] Motor desligado (1000 us)!");
    } 
    else if (isDigit(c)) {
      String input = String(c) + Serial.readStringUntil('\n');
      int valor = input.toInt();
      
      if (valor >= 0 && valor <= 100) {
        pulsoAtual = map(valor, 0, 100, MIN_PULSE, MAX_PULSE);
        esc.writeMicroseconds(pulsoAtual);
      } else if (valor >= 1000 && valor <= 2000) {
        pulsoAtual = constrain(valor, MIN_PULSE, MAX_PULSE);
        esc.writeMicroseconds(pulsoAtual);
      } else {
        Serial.println("[ERRO] Digite um percentual entre 0 e 100.");
      }
    }
  }

  // 2. Amostragem do ADXL345 a cada 1 ms (1000 Hz)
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

      // Conversão direta para gravidades (g)
      float zG = zRaw * 0.00390625;

      // Filtro passa-baixas para remover a componente DC da gravidade (1g estático)
      mediaMovelZ = (mediaMovelZ * 0.99) + (zG * 0.01);
      float zAC = zG - mediaMovelZ; // Sinal dinâmico de oscilação pura

      if (zAC > zMax) zMax = zAC;
      if (zAC < zMin) zMin = zAC;

      // Detecção de frequência com histerese (0.15g de limiar contra ruído de motor)
      if (estadoSinal <= 0 && zAC > 0.15) {
        cruzamentosZero++;
        estadoSinal = 1;
      } 
      else if (estadoSinal >= 0 && zAC < -0.15) {
        cruzamentosZero++;
        estadoSinal = -1;
      }
    }
  }

  // 3. Exibição periódica no Serial a cada 500 ms (2 vezes por segundo)
  if (millis() - ultimoPrint >= 500) {
    unsigned long duracaoMs = millis() - tempoInicioJanela;
    
    // Cada ciclo senoidal completo conta 2 cruzamentos
    float freqHz = ((float)cruzamentosZero / 2.0) / (duracaoMs / 1000.0);
    float amplitudePicoG = (zMax - zMin) / 2.0;
    if (amplitudePicoG < 0.0) amplitudePicoG = 0.0;

    int pct = map(pulsoAtual, MIN_PULSE, MAX_PULSE, 0, 100);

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

void exibirMenu() {
  Serial.println("--------------------------------------------------");
  Serial.println("COMANDOS DO MONITOR SERIAL:");
  Serial.println("  '0 a 100' : Define % do motor (ex: 15 e Enter)");
  Serial.println("  '+' ou '-' : Incrementa/decrementa ~2.5%");
  Serial.println("  's' ou ESPACO : PARADA DE EMERGENCIA (1000 us)");
  Serial.println("--------------------------------------------------\n");
}
