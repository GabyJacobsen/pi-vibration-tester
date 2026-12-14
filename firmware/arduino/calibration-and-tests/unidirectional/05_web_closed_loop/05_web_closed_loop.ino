/*
 * =====================================================================================
 * PROJETO INTEGRADOR ELETROMECÂNICO - IFSC / AD ASTRA
 * BANCADA INERCIAL DE VIBRAÇÃO PARAMETRIZÁVEL (0 a 233 Hz) - OBSAT
 *
 * Arquivo: 05_main_web_controller.cpp (Baseado no Ensaio 04 + Plataforma Web Dual-Core)
 *
 * Arquitetura Modular:
 *   - 05_main_web_controller.cpp (Core 1): FSM LCD 16x2, Joystick, ADXL345 1 kHz, ESC PWM
 *   - vibration_buffers.h: Gravação em RAM da série temporal e janela 1 kHz p/ FFT no navegador
 *   - web_server.h (Core 0): Wi-Fi AP+STA, Captive Portal DNS, mDNS, API REST e Nuvem
 *   - web_page.h: Interface SPA Ad Astra + IFSC (Dark/Light Mode + FFT Radix-2 em JS)
 *
 * Hardware (Placa V2):
 *   - ESP32-WROOM-32
 *   - ADXL345 (GY-291) via I2C (SDA=26, SCL=25, Addr=0x53)
 *   - Display LCD 16x2 I2C PCF8574 (Addr=0x27 ou 0x3F)
 *   - ESC Unidirecional (Sinal PWM no GPIO 13, 1000 us a 2000 us)
 *   - Módulo Joystick Analógico: VRx=GPIO 34, VRy=GPIO 35 (ADC1), SW=GPIO 32 (PULLUP)
 * =====================================================================================
 */

#include <Arduino.h>
#include <Wire.h>
#include <ESP32Servo.h>
#include <LiquidCrystal_I2C.h>
#include "vibration_buffers.h"
#include "web_server.h"

// =====================================================================================
// 1. CONFIGURAÇÕES DE HARDWARE E CONSTANTES FÍSICAS
// =====================================================================================
#define ADXL345_ADDR          0x53
#define ADXL345_BW_RATE       0x2C
#define ADXL345_POWER_CTL     0x2D
#define ADXL345_DATA_FORMAT   0x31
#define ADXL345_DATAX0        0x32

#define LCD_ADDR              0x27 // Se não exibir caracteres, altere para 0x3F

// Pinagem Oficial da Placa V2
const int PIN_I2C_SDA   = 26;  // Barramento I2C SDA (ADXL345 + LCD)
const int PIN_I2C_SCL   = 25;  // Barramento I2C SCL (ADXL345 + LCD)
const int PIN_ESC       = 13;  // Saída de sinal PWM da ESC (GPIO 13)
const int PIN_JOY_X     = 34;  // Eixo X do Joystick (ADC1)
const int PIN_JOY_Y     = 35;  // Eixo Y do Joystick (ADC1)
const int PIN_JOY_SW    = 32;  // Pushbutton do Joystick (Digital Input PULLUP)

// Parâmetros da ESC Unidirecional
const int MIN_PULSE     = 1000; // 1000 us = Motor parado (repouso)
const int START_PULSE   = 1080; // Pulso mínimo para vencer a inércia do rotor
const int MAX_PULSE_SEG = 1750; // Teto de segurança para evitar sobrecorrente na bancada

// Limiares e Zona Morta do Joystick (ADC 12 bits: 0 a 4095)
const int JOY_THRESHOLD_LOW  = 1000;
const int JOY_THRESHOLD_HIGH = 3000;

// Caracteres Customizados na Memória CGRAM do LCD (5x8 pixels)
byte charArrowLeft[8] = {
  B00010, B00110, B01110, B11110, B01110, B00110, B00010, B00000
};
byte charArrowRight[8] = {
  B01000, B01100, B01110, B01111, B01110, B01100, B01000, B00000
};

// =====================================================================================
// 2. MÁQUINA DE ESTADOS FINITA (FSM) E VARIÁVEIS DE SISTEMA
// =====================================================================================
enum FsmState {
  STATE_BOOT_SPLASH,
  STATE_MENU_MAIN,
  STATE_OBSAT_CONFIRM,
  STATE_CUSTOM_SELECT_MODE,
  STATE_CUSTOM_FREQ_SET,
  STATE_CUSTOM_TIME_SET,
  STATE_CUSTOM_CONFIRM,
  STATE_CUSTOM_RANDOM_CONFIRM,
  STATE_TEST_RUNNING,
  STATE_TEST_FINISHED,
  STATE_EMERGENCY_STOP
};

enum CustomMode {
  MODE_FIXA,
  MODE_RAMPA,
  MODE_RANDOM
};

enum JoyAction {
  ACT_NONE,
  ACT_UP,
  ACT_DOWN,
  ACT_LEFT,
  ACT_RIGHT,
  ACT_CLICK
};

volatile FsmState currentState = STATE_BOOT_SPLASH;
volatile CustomMode currentCustomMode = MODE_FIXA;
volatile bool modoObsatAtivo = true;
volatile bool disparadoViaWeb = false;
volatile bool watchdogSensorHabilitado = true;  // Pode ser desativado via Web para testes a seco (sem motor 12V)

// Instâncias de Periféricos e Gravador de Buffers
Servo esc;
LiquidCrystal_I2C lcd(LCD_ADDR, 16, 2);
VibrationDataRecorder dataRecorder;

// Variáveis de Controle de Navegação da IHM
int menuSelection = 0;       // 0: OBSAT, 1: CUSTOM
int obsatConfirmSel = 1;     // 0: [◄], 1: [INICIAR]
int customConfirmSel = 1;    // 0: [◄], 1: [INICIAR]
int randomConfirmSel = 1;    // 0: [◄], 1: [INICIAR]
int finishSel = 0;           // 0: [NOVO], 1: [RELAT]
int focusRow = 0;            // 0: Linha superior (valor), 1: Linha inferior (botões)
int buttonNavSel = 1;        // 0: [◄], 1: [►]
bool joyLocked = false;
bool btnLocked = false;
volatile bool precisaAtualizarLCD = true;

// Parâmetros do Ensaio
volatile int targetFreq = 230;
volatile int targetTimeSec = 60;
volatile int remainingTimeSec = 60;
unsigned long inicioEnsaioMs = 0;

// Variáveis de Aquisição Inercial Triaxial (ADXL345)
unsigned long timerAmostraSensor = 0;
float mediaMovelX = 0.0f;
float mediaMovelY = 0.0f;
float mediaMovelZ = 0.0f;
float xMax = -50.0f, xMin = 50.0f;
float yMax = -50.0f, yMin = 50.0f;
float zMax = -50.0f, zMin = 50.0f;
int cruzamentosZero = 0;
int estadoSinal = 0;
unsigned long tempoInicioJanela = 0;

// Telemetria Calculada em Tempo Real (compartilhada com Core 0)
volatile float freqMedidaHz = 0.0f;
volatile float curGX = 0.0f;
volatile float curGY = 0.0f;
volatile float acelPicoG = 0.0f;

// Variáveis de Malha de Controle da ESC
volatile int pulsoAtualPWM = MIN_PULSE;
volatile float setpointDinamicoHz = 0.0f;
unsigned long timerControle = 0;
unsigned long timerEnsaioSegundo = 0;
unsigned long timerSemSinalSensor = 0;
volatile bool sensorWatchdogFalha = false;

// Tabela de Patamares para o Modo RANDOM
const int patamaresRandom[7] = {40, 80, 110, 140, 175, 205, 230};
int indiceRandomAtual = 0;
int tempoNoPatamar = 0;

// Protótipos
void iniciarEnsaio(bool viaWeb = false);

// =====================================================================================
// FUNÇÕES DE INTERFACE COM O SERVIDOR WEB (CORE 0 <-> CORE 1)
// =====================================================================================
bool estaExecutandoEnsaio() {
  return currentState == STATE_TEST_RUNNING;
}

String obterEstadoFsmString() {
  if (currentState == STATE_TEST_RUNNING) return "EXECUTANDO";
  if (currentState == STATE_EMERGENCY_STOP) return sensorWatchdogFalha ? "E-STOP (SENSOR)" : "E-STOP";
  if (currentState == STATE_TEST_FINISHED) return "CONCLUIDO";
  return "PRONTA";
}

void resetarEmergenciaViaWeb() {
  esc.writeMicroseconds(MIN_PULSE);
  pulsoAtualPWM = MIN_PULSE;
  sensorWatchdogFalha = false;
  currentState = STATE_MENU_MAIN;
  precisaAtualizarLCD = true;
  Serial.println("\n[SISTEMA] Bancada rearmada via Plataforma Web (STATE_MENU_MAIN).");
}

String obterModoAtivoString() {
  if (modoObsatAtivo) return "OBSAT";
  if (currentCustomMode == MODE_RAMPA) return "RAMPA";
  if (currentCustomMode == MODE_RANDOM) return "RANDOM";
  return "FIXA";
}

void iniciarEnsaioViaWeb(const String &modo, int freq, int duracao) {
  if (currentState == STATE_TEST_RUNNING) return;

  if (modo == "OBSAT") {
    modoObsatAtivo = true;
    targetFreq = 230;
    targetTimeSec = (duracao > 0 && duracao <= 300) ? duracao : 60;
  } else {
    modoObsatAtivo = false;
    targetFreq = constrain(freq, 10, 250);
    targetTimeSec = constrain(duracao, 5, 300);
    if (modo == "FIXA") currentCustomMode = MODE_FIXA;
    else if (modo == "RAMPA") currentCustomMode = MODE_RAMPA;
    else if (modo == "RANDOM") currentCustomMode = MODE_RANDOM;
  }
  iniciarEnsaio(true);
}

// =====================================================================================
// 3. CAMADA DE COMUNICAÇÃO DE BAIXO NÍVEL (I2C / ADXL345)
// =====================================================================================
void writeRegister(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(ADXL345_ADDR);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

void initADXL345() {
  writeRegister(ADXL345_POWER_CTL, 0x08);     // Inicia medição
  writeRegister(ADXL345_DATA_FORMAT, 0x0B);   // Escala full-res +/- 16g (3.9 mg/LSB)
  writeRegister(ADXL345_BW_RATE, 0x0E);       // Taxa ODR = 1600 Hz
}

// Amostragem rígida a 1 kHz (executada a cada 1000 microssegundos no Core 1)
void processarAmostragemInercial() {
  Wire.beginTransmission(ADXL345_ADDR);
  Wire.write(ADXL345_DATAX0);
  Wire.endTransmission(false);
  Wire.requestFrom((uint8_t)ADXL345_ADDR, (uint8_t)6);

  if (Wire.available() >= 6) {
    int16_t xRaw = Wire.read() | (Wire.read() << 8);
    int16_t yRaw = Wire.read() | (Wire.read() << 8);
    int16_t zRaw = Wire.read() | (Wire.read() << 8);

    // Se o ensaio está rodando, armazena o inteiro bruto na janela de 1024 amostras p/ FFT
    if (currentState == STATE_TEST_RUNNING) {
      dataRecorder.registrarAmostra1kHz(zRaw, remainingTimeSec);
    }

    float xG = xRaw * 0.00390625f;
    float yG = yRaw * 0.00390625f;
    float zG = zRaw * 0.00390625f;

    // Desacoplamento da componente DC nos 3 eixos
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

    // Detecção de cruzamento de zero com histerese (+/- 0.15g) contra ruído mecânico
    if (estadoSinal <= 0 && zAC > 0.15f) {
      cruzamentosZero++;
      estadoSinal = 1;
    } else if (estadoSinal >= 0 && zAC < -0.15f) {
      cruzamentosZero++;
      estadoSinal = -1;
    }
  }
}

// =====================================================================================
// 4. CAMADA DE ENTRADA DO JOYSTICK COM FILTRO DE ZONA MORTA
// =====================================================================================
JoyAction lerJoystick() {
  int x = analogRead(PIN_JOY_X);
  int y = analogRead(PIN_JOY_Y);
  bool click = (digitalRead(PIN_JOY_SW) == LOW);

  if (btnLocked) {
    if (!click) {
      btnLocked = false;
    }
    return ACT_NONE;
  }

  if (click) {
    delay(25);
    if (digitalRead(PIN_JOY_SW) == LOW) {
      btnLocked = true;
      return ACT_CLICK;
    }
  }

  if (joyLocked) {
    if (x > JOY_THRESHOLD_LOW + 300 && x < JOY_THRESHOLD_HIGH - 300 &&
        y > JOY_THRESHOLD_LOW + 300 && y < JOY_THRESHOLD_HIGH - 300) {
      joyLocked = false;
    }
    return ACT_NONE;
  }

  // Mapeamento invertido (180 graus): módulo montado com o terminal para o lado direito
  if (x > JOY_THRESHOLD_HIGH) { joyLocked = true; return ACT_LEFT;  }
  if (x < JOY_THRESHOLD_LOW)  { joyLocked = true; return ACT_RIGHT; }
  if (y > JOY_THRESHOLD_HIGH) { joyLocked = true; return ACT_UP;    }
  if (y < JOY_THRESHOLD_LOW)  { joyLocked = true; return ACT_DOWN;  }

  return ACT_NONE;
}

// =====================================================================================
// 5. FORMATAÇÃO VISUAL E GERENCIADOR DO DISPLAY LCD (16x2)
// =====================================================================================
void formatarLinhaParametros(int f, int t, char* out, size_t maxLen) {
  char tStr[8];
  if (t < 60) {
    snprintf(tStr, sizeof(tStr), "%2d s", t);
  } else {
    float m = t / 60.0f;
    snprintf(tStr, sizeof(tStr), "%04.1f min", m);
  }
  snprintf(out, maxLen, " %3dHz | %-8s", f, tStr);
}

void atualizarTelaLCD() {
  char buffer[17];

  switch (currentState) {
    case STATE_BOOT_SPLASH:
      lcd.setCursor(0, 0); lcd.print("BANCADA OBSAT   ");
      lcd.setCursor(0, 1); lcd.print(" ARMANDO ESC... ");
      break;

    case STATE_MENU_MAIN:
      lcd.setCursor(0, 0); lcd.print(" MODO DE ENSAIO ");
      lcd.setCursor(0, 1);
      if (menuSelection == 0) {
        lcd.print(">OBSAT   CUSTOM ");
      } else {
        lcd.print(" OBSAT  >CUSTOM ");
      }
      break;

    case STATE_OBSAT_CONFIRM:
      lcd.setCursor(0, 0); lcd.print(" 230Hz | 1 min  ");
      lcd.setCursor(0, 1);
      if (obsatConfirmSel == 0) {
        lcd.print(">["); lcd.write(0); lcd.print("]   [INICIAR] ");
      } else {
        lcd.print(" ["); lcd.write(0); lcd.print("]  >[INICIAR] ");
      }
      break;

    case STATE_CUSTOM_SELECT_MODE:
      lcd.setCursor(0, 0);
      if (currentCustomMode == MODE_FIXA)   lcd.print(focusRow == 0 ? ">MODO:< FIXA >  " : " MODO:< FIXA >  ");
      if (currentCustomMode == MODE_RAMPA)  lcd.print(focusRow == 0 ? ">MODO:< RAMPA > " : " MODO:< RAMPA > ");
      if (currentCustomMode == MODE_RANDOM) lcd.print(focusRow == 0 ? ">MODO:< RANDOM >" : " MODO:< RANDOM >");

      lcd.setCursor(0, 1);
      if (focusRow == 1) {
        if (buttonNavSel == 0) {
          lcd.print(" >["); lcd.write(0); lcd.print("]      ["); lcd.write(1); lcd.print("]  ");
        } else {
          lcd.print("  ["); lcd.write(0); lcd.print("]     >["); lcd.write(1); lcd.print("]  ");
        }
      } else {
        lcd.print("  ["); lcd.write(0); lcd.print("]      ["); lcd.write(1); lcd.print("]  ");
      }
      break;

    case STATE_CUSTOM_FREQ_SET:
      lcd.setCursor(0, 0);
      snprintf(buffer, sizeof(buffer), "Freq: < %3d Hz >", targetFreq);
      lcd.print(focusRow == 0 ? ">" : " ");
      lcd.print(buffer);

      lcd.setCursor(0, 1);
      if (focusRow == 1) {
        if (buttonNavSel == 0) {
          lcd.print(" >["); lcd.write(0); lcd.print("]      ["); lcd.write(1); lcd.print("]  ");
        } else {
          lcd.print("  ["); lcd.write(0); lcd.print("]     >["); lcd.write(1); lcd.print("]  ");
        }
      } else {
        lcd.print("  ["); lcd.write(0); lcd.print("]      ["); lcd.write(1); lcd.print("]  ");
      }
      break;

    case STATE_CUSTOM_TIME_SET:
      lcd.setCursor(0, 0);
      if (targetTimeSec < 60) {
        snprintf(buffer, sizeof(buffer), "Tempo:<  %2d seg>", targetTimeSec);
      } else {
        snprintf(buffer, sizeof(buffer), "Tempo:< %4.1f min>", targetTimeSec / 60.0f);
      }
      lcd.print(focusRow == 0 ? ">" : " ");
      lcd.print(buffer);

      lcd.setCursor(0, 1);
      if (focusRow == 1) {
        if (buttonNavSel == 0) {
          lcd.print(" >["); lcd.write(0); lcd.print("]      ["); lcd.write(1); lcd.print("]  ");
        } else {
          lcd.print("  ["); lcd.write(0); lcd.print("]     >["); lcd.write(1); lcd.print("]  ");
        }
      } else {
        lcd.print("  ["); lcd.write(0); lcd.print("]      ["); lcd.write(1); lcd.print("]  ");
      }
      break;

    case STATE_CUSTOM_CONFIRM:
      lcd.setCursor(0, 0);
      formatarLinhaParametros(targetFreq, targetTimeSec, buffer, sizeof(buffer));
      lcd.print(buffer);

      lcd.setCursor(0, 1);
      if (customConfirmSel == 0) {
        lcd.print(">["); lcd.write(0); lcd.print("]   [INICIAR] ");
      } else {
        lcd.print(" ["); lcd.write(0); lcd.print("]  >[INICIAR] ");
      }
      break;

    case STATE_CUSTOM_RANDOM_CONFIRM:
      lcd.setCursor(0, 0); lcd.print("DEGRAUS ALEATOR.");
      lcd.setCursor(0, 1);
      if (randomConfirmSel == 0) {
        lcd.print(">["); lcd.write(0); lcd.print("]   [INICIAR] ");
      } else {
        lcd.print(" ["); lcd.write(0); lcd.print("]  >[INICIAR] ");
      }
      break;

    case STATE_TEST_RUNNING:
      lcd.setCursor(0, 0);
      snprintf(buffer, sizeof(buffer), "TEMPO:%02ds [%s]", remainingTimeSec, disparadoViaWeb ? "WEB" : "IHM");
      lcd.print(buffer);

      lcd.setCursor(0, 1);
      snprintf(buffer, sizeof(buffer), " %5.1fHz  %4.2fg ", freqMedidaHz, acelPicoG);
      lcd.print(buffer);
      break;

    case STATE_TEST_FINISHED:
      lcd.setCursor(0, 0); lcd.print("ENSAIO CONCLUIDO");
      lcd.setCursor(0, 1);
      if (finishSel == 0) {
        lcd.print(">[NOVO]   [RELAT]");
      } else {
        lcd.print(" [NOVO]  >[RELAT]");
      }
      break;

    case STATE_EMERGENCY_STOP:
      lcd.setCursor(0, 0);
      if (sensorWatchdogFalha) {
        lcd.print("ERRO NO SENSOR! ");
      } else {
        lcd.print("PARADA EMERGENC.");
      }
      lcd.setCursor(0, 1);
      lcd.print("MOTOR DESLIGADO ");
      break;
  }

  precisaAtualizarLCD = false;
}

// =====================================================================================
// 6. MOTOR CONTROL & DINÂMICA DE MALHA FECHADA
// =====================================================================================
void acionarParadaEmergencia(bool falhaSensor) {
  esc.writeMicroseconds(MIN_PULSE);
  pulsoAtualPWM = MIN_PULSE;
  sensorWatchdogFalha = falhaSensor;
  currentState = STATE_EMERGENCY_STOP;
  precisaAtualizarLCD = true;
  Serial.println(falhaSensor ? "\n[WATCHDOG] FALHA DE LEITURA DO ADXL345! CORTE DE PWM." : "\n[ALERTA] PARADA DE EMERGENCIA ACIONADA!");
}

void iniciarEnsaio(bool viaWeb) {
  disparadoViaWeb = viaWeb;
  if (!viaWeb && currentState == STATE_OBSAT_CONFIRM) {
    modoObsatAtivo = true;
    targetFreq = 230;
    targetTimeSec = 60;
  } else if (!viaWeb) {
    modoObsatAtivo = false;
  }

  remainingTimeSec = targetTimeSec;
  pulsoAtualPWM = MIN_PULSE;
  tempoNoPatamar = 0;
  indiceRandomAtual = 0;
  sensorWatchdogFalha = false;
  timerSemSinalSensor = millis();
  inicioEnsaioMs = millis();

  // Prepara os buffers em RAM para gravar a série temporal e a janela 1 kHz p/ FFT
  dataRecorder.iniciarGravacao(obterModoAtivoString(), targetFreq, targetTimeSec);

  currentState = STATE_TEST_RUNNING;
  precisaAtualizarLCD = true;
  timerEnsaioSegundo = millis();
}

// Algoritmo de malha fechada executado a cada 100 ms (10 Hz)
void processarMalhaControle() {
  if (currentState != STATE_TEST_RUNNING) return;

  // 1. Definição do Setpoint Dinâmico conforme o Modo de Operação
  if (modoObsatAtivo || currentCustomMode == MODE_FIXA) {
    setpointDinamicoHz = (float)targetFreq;
  }
  else if (currentCustomMode == MODE_RAMPA) {
    float tempoDecorrido = (float)(targetTimeSec - remainingTimeSec);
    float t70 = targetTimeSec * 0.70f;

    if (tempoDecorrido <= t70) {
      setpointDinamicoHz = 20.0f + ((float)targetFreq - 20.0f) * (tempoDecorrido / t70);
    } else {
      float t30 = targetTimeSec * 0.30f;
      float tempoNaDescida = tempoDecorrido - t70;
      setpointDinamicoHz = (float)targetFreq * (1.0f - (tempoNaDescida / t30));
      if (setpointDinamicoHz < 0.0f) setpointDinamicoHz = 0.0f;
    }
  }
  else if (currentCustomMode == MODE_RANDOM) {
    setpointDinamicoHz = (float)patamaresRandom[indiceRandomAtual];
  }

  // 2. Watchdog de Segurança Ativo
  if (watchdogSensorHabilitado && pulsoAtualPWM > (START_PULSE + 30) && freqMedidaHz <= 3.0f) {
    if (millis() - timerSemSinalSensor > 1500) {
      acionarParadaEmergencia(true);
      return;
    }
  } else {
    timerSemSinalSensor = millis();
  }

  // 3. Soft-Start Integrativo em Malha Fechada
  if (pulsoAtualPWM < START_PULSE) {
    pulsoAtualPWM = START_PULSE;
  } else {
    float erro = setpointDinamicoHz - freqMedidaHz;

    if (abs(erro) > 2.0f) {
      if (erro > 15.0f) {
        pulsoAtualPWM += 4;
      } else if (erro > 0) {
        pulsoAtualPWM += 1;
      } else if (erro < -15.0f) {
        pulsoAtualPWM -= 4;
      } else {
        pulsoAtualPWM -= 1;
      }
    }
  }

  pulsoAtualPWM = constrain(pulsoAtualPWM, MIN_PULSE, MAX_PULSE_SEG);
  esc.writeMicroseconds(pulsoAtualPWM);
}

// =====================================================================================
// 7. SETUP E INICIALIZAÇÃO
// =====================================================================================
void setup() {
  Serial.begin(115200);
  delay(500);

  Serial.println("\n=======================================================");
  Serial.println("  BANCADA DE VIBRACAO OBSAT - FIRMWARE WEB v3.0        ");
  Serial.println("  Equipe Ad Astra • IFSC Campus Florianopolis          ");
  Serial.println("=======================================================");

  // 1. Configuração I2C na ESP32 (400 kHz Fast-Mode)
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(400000);

  // 2. Inicialização do Display LCD
  lcd.init();
  lcd.backlight();
  lcd.createChar(0, charArrowLeft);
  lcd.createChar(1, charArrowRight);
  atualizarTelaLCD();

  // 3. Configuração dos Pinos do Joystick
  pinMode(PIN_JOY_SW, INPUT_PULLUP);

  // 4. Inicialização do ADXL345
  initADXL345();

  // 5. Configuração do Servo PWM da ESC (50 Hz no GPIO 13)
  ESP32PWM::allocateTimer(0);
  esc.setPeriodHertz(50);
  esc.attach(PIN_ESC, MIN_PULSE, 2000);

  // Rotina Obrigatória de Armamento da ESC Unidirecional (3,5 segundos a 1000 us)
  Serial.println("[ESC] Enviando pulso neutro de 1000 us para armamento...");
  esc.writeMicroseconds(MIN_PULSE);
  delay(3500);

  // 6. Inicia Servidor Web, Captive Portal e mDNS no Core 0
  iniciarServidorWebCore0();

  Serial.println("[SISTEMA] ESC armada e Plataforma Web ativa!");
  currentState = STATE_MENU_MAIN;
  atualizarTelaLCD();

  tempoInicioJanela = millis();
}

// =====================================================================================
// 8. LOOP PRINCIPAL NO CORE 1 (TEMPO REAL ESTRITO: SENSOR, ESC E IHM LCD)
// =====================================================================================
void loop() {
  // -----------------------------------------------------------------------------------
  // TAREFA 1: Amostragem Inercial Contínua a 1 kHz (ADXL345)
  // -----------------------------------------------------------------------------------
  if (micros() - timerAmostraSensor >= 1000) {
    timerAmostraSensor = micros();
    processarAmostragemInercial();
  }

  // -----------------------------------------------------------------------------------
  // TAREFA 2: Processamento dos Cruzamentos de Zero e Picos Triaxiais (a cada 200 ms)
  // -----------------------------------------------------------------------------------
  if (millis() - tempoInicioJanela >= 200) {
    unsigned long duracaoMs = millis() - tempoInicioJanela;
    freqMedidaHz = ((float)cruzamentosZero / 2.0f) / ((float)duracaoMs / 1000.0f);

    float px = (xMax - xMin) / 2.0f;
    float py = (yMax - yMin) / 2.0f;
    float pz = (zMax - zMin) / 2.0f;

    curGX = (px > 0.0f && px < 50.0f) ? px : 0.0f;
    curGY = (py > 0.0f && py < 50.0f) ? py : 0.0f;
    acelPicoG = (pz > 0.0f && pz < 50.0f) ? pz : 0.0f;

    // Reset dos integradores da janela
    xMax = -50.0f; xMin = 50.0f;
    yMax = -50.0f; yMin = 50.0f;
    zMax = -50.0f; zMin = 50.0f;
    cruzamentosZero = 0;
    tempoInicioJanela = millis();

    if (currentState == STATE_TEST_RUNNING) {
      float elapsedSec = (millis() - inicioEnsaioMs) / 1000.0f;
      dataRecorder.registrarPontoTemporal(elapsedSec, freqMedidaHz, curGX, curGY, acelPicoG);
      precisaAtualizarLCD = true;
    }
  }

  // -----------------------------------------------------------------------------------
  // TAREFA 3: Malha de Controle da ESC (a cada 100 ms / 10 Hz)
  // -----------------------------------------------------------------------------------
  if (millis() - timerControle >= 100) {
    timerControle = millis();
    processarMalhaControle();
  }

  // -----------------------------------------------------------------------------------
  // TAREFA 4: Cronômetro de Ensaio e Dinâmica de Patamares (a cada 1 segundo)
  // -----------------------------------------------------------------------------------
  if (currentState == STATE_TEST_RUNNING && (millis() - timerEnsaioSegundo >= 1000)) {
    timerEnsaioSegundo = millis();
    remainingTimeSec--;

    if (!modoObsatAtivo && currentCustomMode == MODE_RANDOM) {
      tempoNoPatamar++;
      if (tempoNoPatamar >= 5) {
        tempoNoPatamar = 0;
        indiceRandomAtual = (indiceRandomAtual + 1) % 7;
      }
    }

    if (remainingTimeSec <= 0) {
      esc.writeMicroseconds(MIN_PULSE);
      pulsoAtualPWM = MIN_PULSE;
      currentState = STATE_TEST_FINISHED;
      finishSel = 0;
    }
    precisaAtualizarLCD = true;
  }

  // -----------------------------------------------------------------------------------
  // TAREFA 5: Varredura de Entradas do Joystick e Navegação na FSM
  // -----------------------------------------------------------------------------------
  JoyAction acao = lerJoystick();

  if (currentState == STATE_TEST_RUNNING) {
    if (acao == ACT_CLICK) {
      acionarParadaEmergencia(false);
    }
  } else {
    switch (currentState) {
      case STATE_MENU_MAIN:
        if (acao == ACT_LEFT || acao == ACT_UP)    { menuSelection = 0; precisaAtualizarLCD = true; }
        if (acao == ACT_RIGHT || acao == ACT_DOWN) { menuSelection = 1; precisaAtualizarLCD = true; }
        if (acao == ACT_CLICK) {
          if (menuSelection == 0) {
            targetFreq = 230;
            targetTimeSec = 60;
            obsatConfirmSel = 1;
            currentState = STATE_OBSAT_CONFIRM;
          } else {
            currentState = STATE_CUSTOM_SELECT_MODE;
            focusRow = 0;
            buttonNavSel = 1;
          }
          precisaAtualizarLCD = true;
        }
        break;

      case STATE_OBSAT_CONFIRM:
        if (acao == ACT_LEFT)  { obsatConfirmSel = 0; precisaAtualizarLCD = true; }
        if (acao == ACT_RIGHT) { obsatConfirmSel = 1; precisaAtualizarLCD = true; }
        if (acao == ACT_CLICK) {
          if (obsatConfirmSel == 0) currentState = STATE_MENU_MAIN;
          else iniciarEnsaio(false);
          precisaAtualizarLCD = true;
        }
        break;

      case STATE_CUSTOM_SELECT_MODE:
        if (acao == ACT_UP)   { focusRow = 0; precisaAtualizarLCD = true; }
        if (acao == ACT_DOWN) { focusRow = 1; precisaAtualizarLCD = true; }

        if (focusRow == 0) {
          if (acao == ACT_LEFT) {
            currentCustomMode = (CustomMode)((currentCustomMode + 2) % 3);
            precisaAtualizarLCD = true;
          }
          if (acao == ACT_RIGHT) {
            currentCustomMode = (CustomMode)((currentCustomMode + 1) % 3);
            precisaAtualizarLCD = true;
          }
          if (acao == ACT_CLICK) { focusRow = 1; precisaAtualizarLCD = true; }
        } else {
          if (acao == ACT_LEFT)  { buttonNavSel = 0; precisaAtualizarLCD = true; }
          if (acao == ACT_RIGHT) { buttonNavSel = 1; precisaAtualizarLCD = true; }
          if (acao == ACT_CLICK) {
            if (buttonNavSel == 0) {
              currentState = STATE_MENU_MAIN;
            } else {
              if (currentCustomMode == MODE_RANDOM) {
                targetFreq = 230;
                targetTimeSec = 60;
                randomConfirmSel = 1;
                currentState = STATE_CUSTOM_RANDOM_CONFIRM;
              } else {
                focusRow = 0;
                buttonNavSel = 1;
                currentState = STATE_CUSTOM_FREQ_SET;
              }
            }
            precisaAtualizarLCD = true;
          }
        }
        break;

      case STATE_CUSTOM_FREQ_SET:
        if (acao == ACT_UP)   { focusRow = 0; precisaAtualizarLCD = true; }
        if (acao == ACT_DOWN) { focusRow = 1; precisaAtualizarLCD = true; }

        if (focusRow == 0) {
          if (acao == ACT_LEFT)  { targetFreq = max(10, (int)targetFreq - 5);  precisaAtualizarLCD = true; }
          if (acao == ACT_RIGHT) { targetFreq = min(250, (int)targetFreq + 5); precisaAtualizarLCD = true; }
          if (acao == ACT_CLICK) { focusRow = 1; precisaAtualizarLCD = true; }
        } else {
          if (acao == ACT_LEFT)  { buttonNavSel = 0; precisaAtualizarLCD = true; }
          if (acao == ACT_RIGHT) { buttonNavSel = 1; precisaAtualizarLCD = true; }
          if (acao == ACT_CLICK) {
            if (buttonNavSel == 0) {
              currentState = STATE_CUSTOM_SELECT_MODE;
              focusRow = 0;
            } else {
              currentState = STATE_CUSTOM_TIME_SET;
              focusRow = 0;
              buttonNavSel = 1;
            }
            precisaAtualizarLCD = true;
          }
        }
        break;

      case STATE_CUSTOM_TIME_SET:
        if (acao == ACT_UP)   { focusRow = 0; precisaAtualizarLCD = true; }
        if (acao == ACT_DOWN) { focusRow = 1; precisaAtualizarLCD = true; }

        if (focusRow == 0) {
          if (acao == ACT_LEFT) {
            if (targetTimeSec <= 60) targetTimeSec = max(15, (int)targetTimeSec - 15);
            else targetTimeSec = max(60, (int)targetTimeSec - 30);
            precisaAtualizarLCD = true;
          }
          if (acao == ACT_RIGHT) {
            if (targetTimeSec < 60) targetTimeSec = targetTimeSec + 15;
            else targetTimeSec = min(300, (int)targetTimeSec + 30);
            precisaAtualizarLCD = true;
          }
          if (acao == ACT_CLICK) { focusRow = 1; precisaAtualizarLCD = true; }
        } else {
          if (acao == ACT_LEFT)  { buttonNavSel = 0; precisaAtualizarLCD = true; }
          if (acao == ACT_RIGHT) { buttonNavSel = 1; precisaAtualizarLCD = true; }
          if (acao == ACT_CLICK) {
            if (buttonNavSel == 0) {
              currentState = STATE_CUSTOM_FREQ_SET;
              focusRow = 0;
            } else {
              customConfirmSel = 1;
              currentState = STATE_CUSTOM_CONFIRM;
            }
            precisaAtualizarLCD = true;
          }
        }
        break;

      case STATE_CUSTOM_CONFIRM:
        if (acao == ACT_LEFT)  { customConfirmSel = 0; precisaAtualizarLCD = true; }
        if (acao == ACT_RIGHT) { customConfirmSel = 1; precisaAtualizarLCD = true; }
        if (acao == ACT_CLICK) {
          if (customConfirmSel == 0) {
            currentState = STATE_CUSTOM_TIME_SET;
            focusRow = 0;
          } else {
            iniciarEnsaio(false);
          }
          precisaAtualizarLCD = true;
        }
        break;

      case STATE_CUSTOM_RANDOM_CONFIRM:
        if (acao == ACT_LEFT)  { randomConfirmSel = 0; precisaAtualizarLCD = true; }
        if (acao == ACT_RIGHT) { randomConfirmSel = 1; precisaAtualizarLCD = true; }
        if (acao == ACT_CLICK) {
          if (randomConfirmSel == 0) currentState = STATE_CUSTOM_SELECT_MODE;
          else iniciarEnsaio(false);
          precisaAtualizarLCD = true;
        }
        break;

      case STATE_TEST_FINISHED:
        if (acao == ACT_LEFT)  { finishSel = 0; precisaAtualizarLCD = true; }
        if (acao == ACT_RIGHT) { finishSel = 1; precisaAtualizarLCD = true; }
        if (acao == ACT_CLICK) {
          if (finishSel == 0) {
            currentState = STATE_MENU_MAIN;
          } else {
            Serial.println("\n--- RELATORIO DO ENSAIO ---");
            Serial.print("Freq. Final: "); Serial.print(freqMedidaHz); Serial.println(" Hz");
            Serial.print("Acel. Pico: "); Serial.print(acelPicoG); Serial.println(" g");
            Serial.println("--------------------------");
          }
          precisaAtualizarLCD = true;
        }
        break;

      case STATE_EMERGENCY_STOP:
        if (acao == ACT_CLICK) {
          sensorWatchdogFalha = false;
          currentState = STATE_MENU_MAIN;
          precisaAtualizarLCD = true;
        }
        break;

      default:
        break;
    }
  }

  // -----------------------------------------------------------------------------------
  // TAREFA 6: Atualização de Hardware do LCD (Sob Demanda)
  // -----------------------------------------------------------------------------------
  if (precisaAtualizarLCD) {
    atualizarTelaLCD();
  }
}
