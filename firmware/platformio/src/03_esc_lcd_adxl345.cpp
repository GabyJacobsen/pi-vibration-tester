#include <Arduino.h>
#include <Wire.h>
#include <ESP32Servo.h>
#include <LiquidCrystal_I2C.h>

void exibirMenu();

// --- REGISTRADORES DO ADXL345 ---
#define ADXL345_ADDR          0x53
#define ADXL345_BW_RATE       0x2C
#define ADXL345_POWER_CTL     0x2D
#define ADXL345_DATA_FORMAT   0x31
#define ADXL345_DATAX0        0x32

// --- ENDEREÃ‡O DO DISPLAY LCD I2C ---
// Geralmente Ã© 0x27 ou 0x3F. Se nÃ£o aparecer texto, altere para 0x3F.
#define LCD_ADDR              0x27
LiquidCrystal_I2C lcd(LCD_ADDR, 16, 2);

// --- LIMITES DA ESC UNIDIRECIONAL ---
const int ESC_PIN   = 13;       // GPIO ligado ao sinal PWM da ESC (GPIO 13 / Pino 15 na placa)
const int MIN_PULSE = 1000;     // 1000 us = 0% (Motor parado)
const int MAX_PULSE = 2000;     // 2000 us = 100% rotaÃ§Ã£o

Servo esc;
int pulsoAtual = MIN_PULSE;

// --- VARIÃVEIS DE AMOSTRAGEM DO SENSOR ---
unsigned long ultimoTempoAmostra = 0;
unsigned long ultimoPrint        = 0;
unsigned long tempoInicioJanela  = 0;

float zMax = -50.0;
float zMin = 50.0;
int cruzamentosZero = 0;
int estadoSinal = 0;            // Histerese (+/- 0.15g contra ruÃ­do mecÃ¢nico)
float mediaMovelZ = 0.0;

// --- CONTROLE DE ATUALIZAÃ‡ÃƒO DO DISPLAY ---
float freqExibidaLCD = -1.0;
float ampExibidaLCD  = -1.0;
const float DELTA_FREQ_MIN = 0.5; // SÃ³ atualiza a freq se variar >= 0.5 Hz

// Escreve em registrador do ADXL345 via I2C
void writeRegister(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(ADXL345_ADDR);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

// Atualiza apenas a linha superior do LCD (PWM e %)
void atualizarLinhaPWM(int pulso) {
  int pct = map(pulso, MIN_PULSE, MAX_PULSE, 0, 100);
  char buffer[17];
  // Formata em exatamente 16 caracteres: "PWM: 1500us (50%)"
  snprintf(buffer, sizeof(buffer), "PWM:%4dus (%2d%%)", pulso, pct);
  lcd.setCursor(0, 0);
  lcd.print(buffer);
}

// Atualiza apenas os campos numÃ©ricos da linha 1 (FrequÃªncia e Amplitude)
void atualizarLinhaMedicoes(float freqHz, float amplitudeG) {
  bool precisaAtualizar = false;

  // 1. Regra da FrequÃªncia: SÃ³ atualiza se houver alteraÃ§Ã£o significativa (>= 0.5 Hz)
  if (abs(freqHz - freqExibidaLCD) >= DELTA_FREQ_MIN || freqExibidaLCD < 0.0) {
    freqExibidaLCD = freqHz;
    precisaAtualizar = true;
  }

  // 2. Regra da Amplitude: Atualiza a cada janela periÃ³dica
  if (abs(amplitudeG - ampExibidaLCD) >= 0.05 || ampExibidaLCD < 0.0) {
    ampExibidaLCD = amplitudeG;
    precisaAtualizar = true;
  }

  // SÃ³ aciona o barramento I2C se algum valor tiver mudado
  if (precisaAtualizar) {
    char buffer[17];
    // Ex: "F: 233.1Hz 4.52g" (16 caracteres com largura fixa)
    snprintf(buffer, sizeof(buffer), "F:%5.1fHz %4.2fg", freqExibidaLCD, ampExibidaLCD);
    lcd.setCursor(0, 1);
    lcd.print(buffer);
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("\n==================================================");
  Serial.println("  BANCADA 233Hz - ADXL345 + ESC + DISPLAY LCD     ");
  Serial.println("==================================================");

  // 1. Inicializa I2C a 400 kHz na ESP32 (SDA=21, SCL=22)
  Wire.begin(21, 22);
  Wire.setClock(400000);

  // 2. Inicializa o Display LCD
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("BANCADA 233Hz");
  lcd.setCursor(0, 1);
  lcd.print("Armando ESC...");

  // 3. ConfiguraÃ§Ã£o dos registradores do ADXL345
  writeRegister(ADXL345_POWER_CTL, 0x08);     // Habilita mediÃ§Ã£o
  writeRegister(ADXL345_DATA_FORMAT, 0x0B);   // Escala +/-16g Full Resolution
  writeRegister(ADXL345_BW_RATE, 0x0E);       // Taxa ODR = 1600 Hz

  // 4. Inicializa o PWM da ESC (50 Hz)
  ESP32PWM::allocateTimer(0);
  esc.setPeriodHertz(50);
  esc.attach(ESC_PIN, MIN_PULSE, MAX_PULSE);

  // SequÃªncia de Armamento da ESC Unidirecional (repouso em 1000 us)
  Serial.println("[STATUS] Enviando 1000 us para armar o ESC...");
  esc.writeMicroseconds(MIN_PULSE);
  delay(3500); // Aguarda bipes de confirmaÃ§Ã£o do ESC

  Serial.println("[OK] ESC ARMADO E SISTEMA PRONTO!");
  exibirMenu();

  // Prepara o layout definitivo da tela
  lcd.clear();
  atualizarLinhaPWM(pulsoAtual);
  atualizarLinhaMedicoes(0.0, 0.0);

  tempoInicioJanela = millis();
}

void loop() {
  // -------------------------------------------------------------
  // 1. CONTROLE DO ESC VIA MONITOR SERIAL
  // -------------------------------------------------------------
  if (Serial.available() > 0) {
    char c = Serial.read();

    if (c == '+' || c == '=') {
      pulsoAtual = constrain(pulsoAtual + 25, MIN_PULSE, MAX_PULSE);
      esc.writeMicroseconds(pulsoAtual);
      atualizarLinhaPWM(pulsoAtual);
    } 
    else if (c == '-' || c == '_') {
      pulsoAtual = constrain(pulsoAtual - 25, MIN_PULSE, MAX_PULSE);
      esc.writeMicroseconds(pulsoAtual);
      atualizarLinhaPWM(pulsoAtual);
    } 
    else if (c == 's' || c == 'S' || c == ' ') {
      pulsoAtual = MIN_PULSE;
      esc.writeMicroseconds(pulsoAtual);
      atualizarLinhaPWM(pulsoAtual);
      Serial.println("\n[PARADA DE EMERGENCIA] Motor desligado (1000 us)!");
    } 
    else if (isDigit(c)) {
      String input = String(c) + Serial.readStringUntil('\n');
      int valor = input.toInt();
      
      if (valor >= 0 && valor <= 100) {
        pulsoAtual = map(valor, 0, 100, MIN_PULSE, MAX_PULSE);
        esc.writeMicroseconds(pulsoAtual);
        atualizarLinhaPWM(pulsoAtual);
      } else if (valor >= 1000 && valor <= 2000) {
        pulsoAtual = constrain(valor, MIN_PULSE, MAX_PULSE);
        esc.writeMicroseconds(pulsoAtual);
        atualizarLinhaPWM(pulsoAtual);
      } else {
        Serial.println("[ERRO] Digite um percentual entre 0 e 100.");
      }
    }
  }

  // -------------------------------------------------------------
  // 2. AMOSTRAGEM DO ADXL345 A CADA 1 ms (1000 Hz)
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

      // ConversÃ£o para g (3.9 mg/LSB)
      float zG = zRaw * 0.00390625;

      // Filtro passa-baixas para desacoplar a gravidade estÃ¡tica (1g)
      mediaMovelZ = (mediaMovelZ * 0.99) + (zG * 0.01);
      float zAC = zG - mediaMovelZ;

      if (zAC > zMax) zMax = zAC;
      if (zAC < zMin) zMin = zAC;

      // Cruzamento de zero com histerese (+/- 0.15g)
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

  // -------------------------------------------------------------
  // 3. EXIBIÃ‡ÃƒO PERIÃ“DICA (A CADA 500 ms)
  // -------------------------------------------------------------
  if (millis() - ultimoPrint >= 500) {
    unsigned long duracaoMs = millis() - tempoInicioJanela;
    
    float freqHz = ((float)cruzamentosZero / 2.0) / (duracaoMs / 1000.0);
    float amplitudePicoG = (zMax - zMin) / 2.0;
    if (amplitudePicoG < 0.0) amplitudePicoG = 0.0;

    int pct = map(pulsoAtual, MIN_PULSE, MAX_PULSE, 0, 100);

    // SaÃ­da no Monitor Serial
    Serial.print("PWM: "); Serial.print(pulsoAtual);
    Serial.print(" us ("); Serial.print(pct);
    Serial.print("%) | Freq: "); Serial.print(freqHz, 1);
    Serial.print(" Hz | Acel. Pico: "); Serial.print(amplitudePicoG, 2);
    Serial.println(" g");

    // AtualizaÃ§Ã£o condicional do LCD
    atualizarLinhaMedicoes(freqHz, amplitudePicoG);

    // Reseta acumuladores da janela de integraÃ§Ã£o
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
  Serial.println("  '0 a 100'     : Define % do motor (ex: 25 e Enter)");
  Serial.println("  '+' ou '-'    : Incrementa/decrementa em 2.5%");
  Serial.println("  's' ou ESPACO : PARADA DE EMERGENCIA (1000 us)");
  Serial.println("--------------------------------------------------\n");
}