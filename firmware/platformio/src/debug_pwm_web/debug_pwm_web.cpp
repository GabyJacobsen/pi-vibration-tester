/*
 * =====================================================================================
 * PROJETO INTEGRADOR ELETROMECÂNICO - IFSC / AD ASTRA
 * BANCADA INERCIAL DE VIBRAÇÃO PARAMETRIZÁVEL (0 a 233 Hz) - OBSAT
 *
 * Arquivo: debug_pwm_web/debug_pwm_web.cpp
 * Objetivo: Firmware de Teste e Caracterização em MALHA ABERTA (sem realimentação)
 *           com controle de PWM em tempo real via Interface Web (/debug), leitura
 *           do acelerômetro ADXL345 a 1 kHz, gravação de ensaio, gráfico PWM x Hz
 *           e exportação CSV no PC ou celular (sem precisar manter USB conectada).
 *
 * Baseado em: 05_main_web_controller.cpp (mesmo hardware da Placa V2 e arquitetura Dual-Core)
 *
 * Hardware (Placa V2):
 *   - ESP32-WROOM-32
 *   - ADXL345 (GY-291) via I2C (SDA=26, SCL=25, Addr=0x53)
 *   - Display LCD 16x2 I2C PCF8574 (Addr=0x27 ou 0x3F)
 *   - ESC Unidirecional (Sinal PWM no GPIO 13, 1000 us a 2000 us)
 *   - Botão SW do Joystick (GPIO 32, PULLUP) atuando como E-STOP físico de emergência
 * =====================================================================================
 */

#include <Arduino.h>
#include <Wire.h>
#include <ESP32Servo.h>
#include <LiquidCrystal_I2C.h>
#include "debug_buffer.h"
#include "debug_web_server.h"

// =====================================================================================
// 1. CONFIGURAÇÕES DE HARDWARE (PLACA V2)
// =====================================================================================
#define ADXL345_ADDR        0x53
#define ADXL345_BW_RATE     0x2C
#define ADXL345_POWER_CTL   0x2D
#define ADXL345_DATA_FORMAT 0x31
#define ADXL345_DATAX0      0x32

#define LCD_ADDR            0x27 // Se não exibir caracteres, altere para 0x3F

const int PIN_I2C_SDA       = 26;
const int PIN_I2C_SCL       = 25;
const int PIN_ESC           = 13;
const int PIN_JOY_SW        = 32; // Pushbutton físico do joystick -> Parada de Emergência

// Limites da ESC Unidirecional
const int MIN_PULSE         = 1000; // 1000 us = Motor parado (0%)
const int MAX_PULSE_SAFE    = 1750; // Teto seguro padrão (mesmo do código 05)
const int MAX_PULSE_HARD    = 2000; // Limite físico máximo da ESC (caso destravado na UI)

// =====================================================================================
// 2. INSTÂNCIAS E VARIÁVEIS COMPARTILHADAS (CORE 1 <-> CORE 0)
// =====================================================================================
Servo esc;
LiquidCrystal_I2C lcd(LCD_ADDR, 16, 2);
DebugTestRecorder debugRecorder;

// Controle em malha aberta (Core 0 solicita -> Core 1 aplica no hardware)
volatile int   pulsoAtualPWM        = MIN_PULSE;
volatile int   pwmSolicitado        = MIN_PULSE;
volatile bool  atualizarPwmPendente = false;
volatile bool  estopAtivo           = false;
volatile bool  estopSolicitado      = false;
volatile int   maxPulsePermitido    = MAX_PULSE_SAFE;

// Comandos de gravação (Core 0 solicita -> Core 1 executa de forma síncrona)
volatile bool  cmdIniciarGravacao   = false;
volatile bool  cmdFinalizarGravacao = false;
volatile bool  cmdLimparGravacao    = false;
volatile bool  cmdMarcarPonto       = false;

// Parâmetros ajustáveis de medição do acelerômetro (padrão idêntico ao código 05)
volatile float histereseG           = 0.15f; // Limiar de histerese do zero-crossing (g)
volatile int   janelaMedicaoMs      = 200;   // Janela de cálculo de frequência (ms)

// Telemetria em tempo real lida pelo Core 0
volatile float freqMedidaHz         = 0.0f;
volatile float curGX                = 0.0f;
volatile float curGY                = 0.0f;
volatile float acelPicoG            = 0.0f;
volatile bool  adxlConectado        = false;

// Variáveis internas de amostragem do ADXL345 (Core 1)
unsigned long timerAmostraSensor    = 0;
unsigned long tempoInicioJanela     = 0;
unsigned long timerPrintSerial      = 0;

float mediaMovelX = 0.0f;
float mediaMovelY = 0.0f;
float mediaMovelZ = 0.0f;
float xMax = -50.0f, xMin = 50.0f;
float yMax = -50.0f, yMin = 50.0f;
float zMax = -50.0f, zMin = 50.0f;
int   cruzamentosZero = 0;
int   estadoSinal     = 0;

bool  btnSwLocked = false;
bool  precisaAtualizarLCD = true;

// =====================================================================================
// 3. FUNÇÕES DE INTERFACE COM O SERVIDOR WEB (CHAMADAS PELO CORE 0)
// =====================================================================================
void solicitarPwmViaWeb(int novoPwm) {
  int limite = maxPulsePermitido;
  int clamped = constrain(novoPwm, MIN_PULSE, limite);
  estopAtivo = false;
  pwmSolicitado = clamped;
  atualizarPwmPendente = true;
}

void solicitarEstopViaWeb() {
  estopSolicitado = true;
}

void configurarLimitePwmViaWeb(bool destravar2000) {
  maxPulsePermitido = destravar2000 ? MAX_PULSE_HARD : MAX_PULSE_SAFE;
  if (pulsoAtualPWM > maxPulsePermitido) {
    pwmSolicitado = maxPulsePermitido;
    atualizarPwmPendente = true;
  }
}

void configurarSensorViaWeb(float novaHisterese, int novaJanelaMs) {
  histereseG = constrain(novaHisterese, 0.05f, 1.50f);
  if (novaJanelaMs == 200 || novaJanelaMs == 250 || novaJanelaMs == 500) {
    janelaMedicaoMs = novaJanelaMs;
  }
}

void solicitarIniciarTesteViaWeb() {
  cmdIniciarGravacao = true;
}

void solicitarFinalizarTesteViaWeb() {
  cmdFinalizarGravacao = true;
}

void solicitarLimparTesteViaWeb() {
  cmdLimparGravacao = true;
}

void solicitarMarcarPontoViaWeb() {
  cmdMarcarPonto = true;
}

// =====================================================================================
// 4. COMUNICAÇÃO I2C / ADXL345 E DISPLAY LCD
// =====================================================================================
bool writeRegister(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(ADXL345_ADDR);
  Wire.write(reg);
  Wire.write(val);
  return (Wire.endTransmission() == 0);
}

bool initADXL345() {
  Wire.beginTransmission(ADXL345_ADDR);
  if (Wire.endTransmission() != 0) {
    return false;
  }
  bool ok = true;
  ok &= writeRegister(ADXL345_POWER_CTL, 0x08);   // Habilita medição
  ok &= writeRegister(ADXL345_DATA_FORMAT, 0x0B); // Escala full-res +/- 16g (3.9 mg/LSB)
  ok &= writeRegister(ADXL345_BW_RATE, 0x0E);     // ODR = 1600 Hz
  return ok;
}

void processarAmostragemInercial() {
  Wire.beginTransmission(ADXL345_ADDR);
  Wire.write(ADXL345_DATAX0);
  if (Wire.endTransmission(false) != 0) {
    adxlConectado = false;
    return;
  }

  Wire.requestFrom((uint8_t)ADXL345_ADDR, (uint8_t)6);
  if (Wire.available() >= 6) {
    adxlConectado = true;
    int16_t xRaw = Wire.read() | (Wire.read() << 8);
    int16_t yRaw = Wire.read() | (Wire.read() << 8);
    int16_t zRaw = Wire.read() | (Wire.read() << 8);

    float xG = xRaw * 0.00390625f;
    float yG = yRaw * 0.00390625f;
    float zG = zRaw * 0.00390625f;

    // Filtro passa-baixas para remover a componente DC (gravidade estática)
    mediaMovelX = (mediaMovelX * 0.99f) + (xG * 0.01f);
    mediaMovelY = (mediaMovelY * 0.99f) + (yG * 0.01f);
    mediaMovelZ = (mediaMovelZ * 0.99f) + (zG * 0.01f);

    float xAC = xG - mediaMovelX;
    float yAC = yG - mediaMovelY;
    float zAC = zG - mediaMovelZ;

    if (xAC > xMax) xMax = xAC;
    if (xAC < xMin) xMin = xAC;
    if (yAC > yMax) yMax = yAC;
    if (yAC < yMin) yMin = yAC;
    if (zAC > zMax) zMax = zAC;
    if (zAC < zMin) zMin = zAC;

    // Detecção de cruzamento de zero no eixo Z com histerese
    float hist = histereseG;
    if (estadoSinal <= 0 && zAC > hist) {
      cruzamentosZero++;
      estadoSinal = 1;
    } else if (estadoSinal >= 0 && zAC < -hist) {
      cruzamentosZero++;
      estadoSinal = -1;
    }
  }
}

void atualizarDisplayLCD() {
  char linha0[17];
  char linha1[17];

  int pct = map(pulsoAtualPWM, MIN_PULSE, MAX_PULSE_HARD, 0, 100);
  if (estopAtivo) {
    snprintf(linha0, sizeof(linha0), "E-STOP!  1000us ");
  } else if (debugRecorder.recording) {
    snprintf(linha0, sizeof(linha0), "REC%4dus (%3d%%)", pulsoAtualPWM, pct);
  } else {
    snprintf(linha0, sizeof(linha0), "PWM%4dus (%3d%%)", pulsoAtualPWM, pct);
  }

  if (!adxlConectado) {
    snprintf(linha1, sizeof(linha1), "ERRO ADXL345 I2C");
  } else {
    snprintf(linha1, sizeof(linha1), "F:%5.1fHz %4.2fg", freqMedidaHz, acelPicoG);
  }

  lcd.setCursor(0, 0);
  lcd.print(linha0);
  lcd.setCursor(0, 1);
  lcd.print(linha1);
  precisaAtualizarLCD = false;
}

void aplicarPulsoESC(int novoPulso) {
  pulsoAtualPWM = constrain(novoPulso, MIN_PULSE, maxPulsePermitido);
  esc.writeMicroseconds(pulsoAtualPWM);
  precisaAtualizarLCD = true;
}

void executarParadaEmergencia(const char* origem) {
  estopAtivo = true;
  pulsoAtualPWM = MIN_PULSE;
  pwmSolicitado = MIN_PULSE;
  atualizarPwmPendente = false;
  esc.writeMicroseconds(MIN_PULSE);
  precisaAtualizarLCD = true;
  Serial.print("\n[E-STOP] Motor desligado (1000 us) via ");
  Serial.println(origem);
}

// =====================================================================================
// 5. CONTROLE OPCIONAL VIA MONITOR SERIAL (IGUAL AOS CÓDIGOS 02/03)
// =====================================================================================
void processarComandosSerial() {
  if (Serial.available() <= 0) return;

  char c = Serial.read();
  if (c == '+' || c == '=') {
    estopAtivo = false;
    aplicarPulsoESC(pulsoAtualPWM + 25);
  } else if (c == '-' || c == '_') {
    estopAtivo = false;
    aplicarPulsoESC(pulsoAtualPWM - 25);
  } else if (c == 's' || c == 'S' || c == ' ') {
    executarParadaEmergencia("Serial");
  } else if (isDigit(c)) {
    String input = String(c) + Serial.readStringUntil('\n');
    int val = input.toInt();
    if (val >= 0 && val <= 100) {
      estopAtivo = false;
      int us = map(val, 0, 100, MIN_PULSE, MAX_PULSE_HARD);
      aplicarPulsoESC(us);
    } else if (val >= 1000 && val <= 2000) {
      estopAtivo = false;
      aplicarPulsoESC(val);
    }
  }
}

// =====================================================================================
// 6. SETUP
// =====================================================================================
void setup() {
  Serial.begin(115200);
  delay(500);

  Serial.println("\n=======================================================");
  Serial.println("  BANCADA OBSAT - MODO DEBUG PWM (MALHA ABERTA WEB)    ");
  Serial.println("  Equipe Ad Astra • IFSC Campus Florianopolis          ");
  Serial.println("=======================================================");

  debugRecorder.begin();

  // 1. I2C na Placa V2 (SDA=26, SCL=25, 400 kHz)
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(400000);

  // 2. Display LCD 16x2
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("DEBUG PWM WEB   ");
  lcd.setCursor(0, 1); lcd.print("ARMANDO ESC...  ");

  // 3. Botão SW do Joystick como E-STOP físico
  pinMode(PIN_JOY_SW, INPUT_PULLUP);

  // 4. Inicializa ADXL345
  adxlConectado = initADXL345();
  Serial.println(adxlConectado
    ? "[ADXL345] Sensor detectado e configurado (1600 Hz, +/-16g)."
    : "[AVISO] ADXL345 nao respondeu em 0x53! Verifique SDA=26 / SCL=25.");

  // 5. Inicializa ESC (50 Hz no GPIO 13) e executa rotina obrigatória de armamento
  ESP32PWM::allocateTimer(0);
  esc.setPeriodHertz(50);
  esc.attach(PIN_ESC, MIN_PULSE, MAX_PULSE_HARD);

  Serial.println("[ESC] Enviando 1000 us por 3.5s para armamento...");
  esc.writeMicroseconds(MIN_PULSE);
  delay(3500);

  // 6. Inicia Servidor Web de Debug no Core 0 (AP Bancada-OBSAT + /debug)
  iniciarServidorDebugWebCore0();

  Serial.println("[PRONTO] Acesse http://192.168.4.1/debug ou http://bancada.local/debug");
  Serial.println("[SERIAL] Comandos: '0-100' (%), '1000-2000' (us), '+'/'-', 's' (E-STOP)");

  atualizarDisplayLCD();
  tempoInicioJanela = millis();
  timerPrintSerial = millis();
}

// =====================================================================================
// 7. LOOP PRINCIPAL NO CORE 1 (TEMPO REAL: ADXL345 1 kHz + ESC MALHA ABERTA + LCD)
// =====================================================================================
void loop() {
  // 1. Botão físico do Joystick -> Parada de Emergência imediata
  bool swPressed = (digitalRead(PIN_JOY_SW) == LOW);
  if (swPressed && !btnSwLocked) {
    btnSwLocked = true;
    executarParadaEmergencia("Botao Fisico Joystick");
  } else if (!swPressed && btnSwLocked) {
    btnSwLocked = false;
  }

  // 2. Processa comandos pendentes da Interface Web (Core 0 -> Core 1)
  if (estopSolicitado) {
    estopSolicitado = false;
    executarParadaEmergencia("Interface Web");
  }

  if (atualizarPwmPendente) {
    atualizarPwmPendente = false;
    aplicarPulsoESC(pwmSolicitado);
  }

  if (cmdIniciarGravacao) {
    cmdIniciarGravacao = false;
    debugRecorder.iniciar();
    // Grava o ponto inicial imediatamente
    debugRecorder.registrar(pulsoAtualPWM, freqMedidaHz, curGX, curGY, acelPicoG, true);
    precisaAtualizarLCD = true;
    Serial.println("[TESTE] Gravacao iniciada (PWM x Frequencia).");
  }

  if (cmdMarcarPonto) {
    cmdMarcarPonto = false;
    debugRecorder.registrar(pulsoAtualPWM, freqMedidaHz, curGX, curGY, acelPicoG, true);
    Serial.printf("[MARCA] Ponto salvo: PWM=%d us | Freq=%.1f Hz | Z=%.2f g\n",
                  pulsoAtualPWM, freqMedidaHz, acelPicoG);
  }

  if (cmdFinalizarGravacao) {
    cmdFinalizarGravacao = false;
    // Grava ponto final antes de encerrar e zera o motor por segurança
    if (debugRecorder.recording) {
      debugRecorder.registrar(pulsoAtualPWM, freqMedidaHz, curGX, curGY, acelPicoG, false);
    }
    debugRecorder.finalizar();
    aplicarPulsoESC(MIN_PULSE);
    precisaAtualizarLCD = true;
    Serial.printf("[TESTE] Finalizado! %u amostras gravadas em %.1fs. Motor em 1000 us.\n",
                  debugRecorder.count, debugRecorder.lastDurationSec);
  }

  if (cmdLimparGravacao) {
    cmdLimparGravacao = false;
    debugRecorder.limpar();
    precisaAtualizarLCD = true;
    Serial.println("[TESTE] Buffer de amostras limpo.");
  }

  // 3. Comandos opcionais via Serial (caso o cabo USB esteja conectado)
  processarComandosSerial();

  // 4. Amostragem Inercial Contínua a 1 kHz (ADXL345)
  if (micros() - timerAmostraSensor >= 1000) {
    timerAmostraSensor = micros();
    processarAmostragemInercial();
  }

  // 5. Cálculo de Frequência e Picos da Janela (padrão 200 ms, configurável)
  unsigned long agora = millis();
  if (agora - tempoInicioJanela >= (unsigned long)janelaMedicaoMs) {
    unsigned long duracaoMs = agora - tempoInicioJanela;
    freqMedidaHz = ((float)cruzamentosZero / 2.0f) / ((float)duracaoMs / 1000.0f);

    float px = (xMax - xMin) / 2.0f;
    float py = (yMax - yMin) / 2.0f;
    float pz = (zMax - zMin) / 2.0f;

    curGX     = (px > 0.0f && px < 50.0f) ? px : 0.0f;
    curGY     = (py > 0.0f && py < 50.0f) ? py : 0.0f;
    acelPicoG = (pz > 0.0f && pz < 50.0f) ? pz : 0.0f;

    xMax = -50.0f; xMin = 50.0f;
    yMax = -50.0f; yMin = 50.0f;
    zMax = -50.0f; zMin = 50.0f;
    cruzamentosZero = 0;
    tempoInicioJanela = agora;

    // Se houver teste em gravação, registra a amostra atual (PWM x Frequência)
    if (debugRecorder.recording) {
      debugRecorder.registrar(pulsoAtualPWM, freqMedidaHz, curGX, curGY, acelPicoG, false);
    }

    precisaAtualizarLCD = true;
  }

  // 6. Log periódico no Serial (a cada 1 segundo, para debug rápido se conectado)
  if (agora - timerPrintSerial >= 1000) {
    timerPrintSerial = agora;
    int pct = map(pulsoAtualPWM, MIN_PULSE, MAX_PULSE_HARD, 0, 100);
    Serial.printf("PWM: %4d us (%3d%%) | Freq: %5.1f Hz | Acel Z: %4.2f g | Rec: %s (%u pts)\n",
                  pulsoAtualPWM, pct, freqMedidaHz, acelPicoG,
                  debugRecorder.recording ? "SIM" : "NAO", debugRecorder.count);
  }

  // 7. Atualização do LCD 16x2
  if (precisaAtualizarLCD) {
    atualizarDisplayLCD();
  }
}
