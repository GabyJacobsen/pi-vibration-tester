#include <Wire.h>
#include <ESP32Servo.h>

// --- REGISTRADORES DO ADXL345 ---
#define ADXL345_ADDR          0x53
#define ADXL345_BW_RATE       0x2C
#define ADXL345_POWER_CTL     0x2D
#define ADXL345_DATA_FORMAT   0x31
#define ADXL345_DATAX0        0x32

// --- LIMITES MECÂNICOS E ELÉTRICOS DA ESC UNIDIRECIONAL ---
const int ESC_PIN       = 18;       // GPIO ligado ao sinal PWM da ESC
const int MIN_PULSE     = 1000;     // 1000 us = 0% (Motor Parado / Armamento)
const int MAX_PULSE_SEG = 1750;     // Trava física em 75% (~14.000 RPM / 233 Hz)

Servo esc;
int pulsoAtual = MIN_PULSE;

// --- PARÂMETROS DO CONTROLE EM MALHA FECHADA ---
float frequenciaAlvo = 0.0;         // Setpoint digitado pelo usuário (Hz)
bool malhaAtiva = false;            // Flag de controle automático ligado/desligado
const float TOLERANCIA_HZ = 2.0;    // Deadband: +/- 2.0 Hz para evitar oscilações contínuas
int falhasSensorConsecutivas = 0;   // Watchdog contra perda de sinal do acelerômetro

// --- VARIÁVEIS DE AMOSTRAGEM DO SENSOR ---
unsigned long ultimoTempoAmostra = 0;
unsigned long ultimoTempoControle = 0;
unsigned long tempoInicioJanela = 0;

float zMax = -50.0;
float zMin = 50.0;
int cruzamentosZero = 0;
int estadoSinal = 0;                // Histerese: -1 (negativo), +1 (positivo)
float mediaMovelZ = 0.0;

// Escreve em um registrador do ADXL345 via I2C
void writeRegister(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(ADXL345_ADDR);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

// Estima o PWM inicial para uma dada frequência (Feedforward)
int estimarPWM(float freqHz) {
  if (freqHz <= 0) return MIN_PULSE;
  // Mapeamento linear aproximado: ~50 Hz em 1200 us até ~233 Hz em 1750 us
  float pwm = 1050.0 + (freqHz * 3.0);
  return constrain((int)pwm, 1100, MAX_PULSE_SEG);
}

void setup() {
  Serial.begin(115200);
  delay(1500);

  Serial.println("\n=======================================================");
  Serial.println("  BANCADA VIBRATORIA 233Hz - CONTROLE EM MALHA FECHADA ");
  Serial.println("=======================================================");

  // 1. Inicializa barramento I2C a 400 kHz (SDA=GPIO21, SCL=GPIO22)
  Wire.begin(21, 22);
  Wire.setClock(400000);

  // 2. Configura ADXL345
  writeRegister(ADXL345_POWER_CTL, 0x08);     // Habilita modo de medição
  writeRegister(ADXL345_DATA_FORMAT, 0x0B);   // Escala +/- 16g Full Resolution
  writeRegister(ADXL345_BW_RATE, 0x0E);       // Taxa interna ODR = 1600 Hz

  // 3. Inicializa PWM da ESC (50 Hz)
  ESP32PWM::allocateTimer(0);
  esc.setPeriodHertz(50);
  esc.attach(ESC_PIN, MIN_PULSE, 2000);

  // ROTINA DE ARMAMENTO DA ESC UNIDIRECIONAL
  Serial.println("[STATUS] Enviando pulso de armamento (1000 us)...");
  esc.writeMicroseconds(MIN_PULSE);
  Serial.println("[AVISO] Ligue a fonte de 12V. Aguardando confirmacao da ESC...");
  delay(3500); // Aguarda bipes de armamento

  Serial.println("[OK] ESC ARMADO E PRONTO!");
  exibirMenu();
  tempoInicioJanela = millis();
}

void loop() {
  // -------------------------------------------------------------
  // 1. LEITURA DE COMANDOS DO USUÁRIO VIA MONITOR SERIAL
  // -------------------------------------------------------------
  if (Serial.available() > 0) {
    char c = Serial.peek();

    // Parada de emergência imediata
    if (c == 's' || c == 'S' || c == ' ') {
      Serial.read();
      paradaEmergencia();
    }
    // Entrada numérica de frequência alvo (ex: 80, 150, 233)
    else if (isDigit(c)) {
      String entrada = Serial.readStringUntil('\n');
      float novoAlvo = entrada.toFloat();

      if (novoAlvo == 0) {
        paradaEmergencia();
      } else if (novoAlvo >= 30.0 && novoAlvo <= 240.0) {
        frequenciaAlvo = novoAlvo;
        malhaAtiva = true;
        falhasSensorConsecutivas = 0;

        // ETAPA 1: SALTO DE PRÉ-POSICIONAMENTO (FEEDFORWARD)
        pulsoAtual = estimarPWM(frequenciaAlvo);
        esc.writeMicroseconds(pulsoAtual);

        Serial.print("\n>>> NOVO ALVO DEFINIDO: ");
        Serial.print(frequenciaAlvo, 1);
        Serial.print(" Hz | Salto Feedforward: ");
        Serial.print(pulsoAtual);
        Serial.println(" us. Aguardando acomodacao mecanica...");
        
        delay(400); // Aguarda rotor vencer a inércia mecânica inicial
        tempoInicioJanela = millis();
      } else {
        Serial.println("[ERRO] Defina um alvo entre 30 Hz e 240 Hz.");
      }
    } else {
      Serial.read(); // Descarta quebras de linha ou caracteres desconhecidos
    }
  }

  // -------------------------------------------------------------
  // 2. AMOSTRAGEM CONTÍNUA DO ACELERÔMETRO A 1 kHz (1000 us)
  // -------------------------------------------------------------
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

      // Conversão para g (3.9 mg/LSB)
      float zG = zRaw * 0.00390625;

      // Filtro passa-baixas para remover a componente DC (1g da gravidade)
      mediaMovelZ = (mediaMovelZ * 0.98) + (zG * 0.02);
      float zAC = zG - mediaMovelZ;

      if (zAC > zMax) zMax = zAC;
      if (zAC < zMin) zMin = zAC;

      // Detecção de cruzamento por zero com histerese (+/- 0.20g contra ruídos)
      if (estadoSinal <= 0 && zAC > 0.20) {
        cruzamentosZero++;
        estadoSinal = 1;
      } else if (estadoSinal >= 0 && zAC < -0.20) {
        cruzamentosZero++;
        estadoSinal = -1;
      }
    }
  }

  // -------------------------------------------------------------
  // 3. MALHA FECHADA + EXIBIÇÃO A CADA JANELA (400 ms)
  // -------------------------------------------------------------
  if (millis() - ultimoTempoControle >= 400) {
    unsigned long duracaoMs = millis() - tempoInicioJanela;
    ultimoTempoControle = millis();

    // Cálculo da frequência e da amplitude de pico
    float freqMedida = ((float)cruzamentosZero / 2.0) / (duracaoMs / 1000.0);
    float amplitudeG = (zMax - zMin) / 2.0;
    if (amplitudeG < 0.0) amplitudeG = 0.0;

    // ALGORITMO DE CONTROLE EM MALHA FECHADA
    if (malhaAtiva && frequenciaAlvo > 0) {
      // Watchdog de segurança: se o motor foi acelerado mas o sensor lê 0 Hz
      if (pulsoAtual > 1200 && freqMedida < 10.0) {
        falhasSensorConsecutivas++;
        if (falhasSensorConsecutivas >= 4) { // ~1.6 segundos sem leitura válida
          Serial.println("\n[ALERTA DE SEGURANCA] Sensor nao detecta vibracao! Cortando motor...");
          paradaEmergencia();
          return;
        }
      } else {
        falhasSensorConsecutivas = 0;
      }

      float erro = frequenciaAlvo - freqMedida;

      // Se o erro estiver fora da banda morta (deadband), faz microajustes
      if (abs(erro) > TOLERANCIA_HZ) {
        int ajustePWM = 0;

        // Ajuste proporcional simplificado e cadenciado
        if (abs(erro) > 25.0)      ajustePWM = (erro > 0) ? 12 : -12;
        else if (abs(erro) > 10.0) ajustePWM = (erro > 0) ? 6 : -6;
        else if (abs(erro) > 4.0)  ajustePWM = (erro > 0) ? 3 : -3;
        else                       ajustePWM = (erro > 0) ? 1 : -1;

        pulsoAtual = constrain(pulsoAtual + ajustePWM, MIN_PULSE, MAX_PULSE_SEG);
        esc.writeMicroseconds(pulsoAtual);
      }
    }

    // TELEMETRIA NO MONITOR SERIAL
    int pct = map(pulsoAtual, MIN_PULSE, 2000, 0, 100);
    Serial.print("Alvo: ");
    Serial.print(frequenciaAlvo, 1);
    Serial.print(" Hz | Medida: ");
    Serial.print(freqMedida, 1);
    Serial.print(" Hz | Acel: ");
    Serial.print(amplitudeG, 2);
    Serial.print(" g | PWM: ");
    Serial.print(pulsoAtual);
    Serial.print(" us (");
    Serial.print(pct);
    Serial.print("%) | ");

    if (!malhaAtiva) {
      Serial.println("Estado: PARADO");
    } else if (abs(frequenciaAlvo - freqMedida) <= TOLERANCIA_HZ) {
      Serial.println("Estado: [ESTABILIZADO]");
    } else {
      Serial.println("Estado: AJUSTANDO...");
    }

    // Reseta acumuladores para a próxima janela
    zMax = -50.0;
    zMin = 50.0;
    cruzamentosZero = 0;
    tempoInicioJanela = millis();
  }
}

void paradaEmergencia() {
  malhaAtiva = false;
  frequenciaAlvo = 0.0;
  pulsoAtual = MIN_PULSE;
  esc.writeMicroseconds(MIN_PULSE);
  falhasSensorConsecutivas = 0;
  Serial.println("\n[PARADA DE EMERGENCIA ACIONADA] Pulso em 1000 us (Motor desligado)!\n");
}

void exibirMenu() {
  Serial.println("-------------------------------------------------------");
  Serial.println("COMANDOS VIA MONITOR SERIAL:");
  Serial.println("  Digite a frequencia desejada e tecle ENTER (ex: 80, 150, 233)");
  Serial.println("  's' ou barra de ESPACO : PARADA DE EMERGENCIA IMEDIATA");
  Serial.println("-------------------------------------------------------\n");
}