/*
 * =====================================================================================
 * PROJETO INTEGRADOR ELETROMECÂNICO - IFSC / AD ASTRA
 * BANCADA INERCIAL DE VIBRAÇÃO PARAMETRIZÁVEL (0 a 233 Hz) - OBSAT
 *
 * Arquivo: 05_main_web_controller.cpp (Plataforma Web Dual-Core + Controle Espectral FFT)
 *
 * Arquitetura Modular (v4.0 — Estabilização Física + Proteção Anti-Pico de Corrente):
 *   - Core 1 (Tempo Real Estrito):
 *       * Amostragem ADXL345 a 1 kHz com Anti-Aliasing (ODR = 800 Hz / BW = 400 Hz)
 *       * Estimador Espectral FFT Radix-2 (256 pts, Hann, interp. parabólica, mediana-3)
 *       * Controlador 2-DOF sincronizado 1:1 com a janela FFT (Feedforward opcional +
 *         PI suave em float + Anti-Windup de taxa + Deadband com histerese)
 *       * Slew-Rate Limiter a 50 Hz (rampa física anti-pico de corrente para ESC/Fonte)
 *       * Atualização de LCD desacoplada entre janelas FFT (zero perda de amostras I2C)
 *   - Core 0 (Protocolo & Rede):
 *       * Wi-Fi AP+STA, Captive Portal DNS, mDNS, API REST e nuvem (comandos via Mailbox)
 *
 * Hardware (Placa 08/09 — ESP32 DevKit V1 30 pinos):
 *   - ADXL345 (GY-291) via I2C (SDA=26, SCL=25, Addr=0x53)
 *   - Display LCD 16x2 I2C PCF8574 (SDA=26, SCL=25, Addr=0x27 ou 0x3F)
 *   - ESC Unidirecional (Sinal PWM no GPIO 13, 1000 us a 2000 us)
 *   - Módulo Joystick Analógico: VRx=GPIO 34, VRy=GPIO 35 (ADC1), SW=GPIO 32 (PULLUP)
 * =====================================================================================
 */

#include <Arduino.h>
#include <Wire.h>
#include <ESP32Servo.h>
#include <LiquidCrystal_I2C.h>
#include "vibration_control.h"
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

// Pinagem Oficial da Placa 08/09 (ESP32 30 Pinos)
const int PIN_I2C_SDA   = 26;  // Barramento I2C SDA (ADXL345 + LCD)
const int PIN_I2C_SCL   = 25;  // Barramento I2C SCL (ADXL345 + LCD)
const int PIN_ESC       = 13;  // Saída de sinal PWM da ESC (GPIO 13)
const int PIN_JOY_X     = 34;  // Eixo X do Joystick (ADC1)
const int PIN_JOY_Y     = 35;  // Eixo Y do Joystick (ADC1)
const int PIN_JOY_SW    = 32;  // Pushbutton do Joystick (Digital Input PULLUP)

// Parâmetros da ESC Unidirecional (alinhados com vibration_control.h)
const int MIN_PULSE     = CTRL_MIN_PULSE_US;   // 1000 us = Motor parado (repouso)
const int START_PULSE   = CTRL_SPIN_START_US;  // 1060 us = Limiar suave de giro
const int MAX_PULSE_SEG = CTRL_MAX_PULSE_US;   // 1750 us = Teto de segurança (75%)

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
// 2. MÁQUINA DE ESTADOS FINITA (FSM), MAILBOX DUAL-CORE E VARIÁVEIS DE SISTEMA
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
  STATE_TEST_STOPPING,      // Desaceleração suave pós-ensaio normal (E-STOP corta instantâneo)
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

enum WebCmdType {
  WCMD_NONE,
  WCMD_START,
  WCMD_ESTOP,
  WCMD_RESET
};

// Mailbox protegida por spinlock para comandos Core 0 -> Core 1
static portMUX_TYPE webCmdMux = portMUX_INITIALIZER_UNLOCKED;
static volatile WebCmdType pendingWebCmd = WCMD_NONE;
static char pendingWebMode[12] = "OBSAT";
static int  pendingWebFreq = 230;
static int  pendingWebTime = 60;

volatile FsmState currentState = STATE_BOOT_SPLASH;
volatile CustomMode currentCustomMode = MODE_FIXA;
volatile bool modoObsatAtivo = true;
volatile bool disparadoViaWeb = false;
volatile bool joystickHabilitado = false;       // Inicia desativado para operar via Web se joystick desconectado
volatile bool watchdogSensorHabilitado = true;  // Pode ser desativado via Web para testes a seco

// Instâncias de Periféricos, Estimador FFT, Controlador e Gravador de Buffers
Servo esc;
LiquidCrystal_I2C lcd(LCD_ADDR, 16, 2);
RealtimeFftEstimator fftEstimator;
EscFrequencyController freqController;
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
bool swLocked = false;
unsigned long timerJoystickMs = 0;
unsigned long ultimoRefreshLcdMs = 0;
volatile bool precisaAtualizarLCD = true;

// Parâmetros do Ensaio
volatile int targetFreq = 230;
volatile int targetTimeSec = 60;
volatile int remainingTimeSec = 60;
unsigned long inicioEnsaioMs = 0;

// Temporizadores de Tempo Real (Core 1)
unsigned long timerAmostraSensor = 0;
unsigned long tempoUltimaJanelaMs = 0;
unsigned long timerSlewRateMs = 0;
unsigned long timerEnsaioSegundo = 0;
unsigned long timerSemSinalSensor = 0;

// Telemetria Calculada em Tempo Real (compartilhada com Core 0)
volatile float freqMedidaHz = 0.0f;
volatile float curGX = 0.0f;
volatile float curGY = 0.0f;
volatile float acelPicoG = 0.0f;
volatile int   pulsoAtualPWM = MIN_PULSE;
volatile float setpointDinamicoHz = 0.0f;
volatile bool  sensorWatchdogFalha = false;

// Tabela de Patamares para o Modo RANDOM
const int patamaresRandom[7] = {40, 80, 110, 140, 175, 205, 230};
int indiceRandomAtual = 0;
int tempoNoPatamar = 0;

// Buffer não-bloqueante para comandos de calibração via Monitor Serial
static char serialLineBuf[40];
static size_t serialLineLen = 0;

// Protótipos
void iniciarEnsaio(bool viaWeb = false);
void acionarParadaEmergencia(bool falhaSensor);
void processarMalhaControleJanela(float elapsedSec, float dtJanelaSec, const SpectralWindowResult &spec);

// =====================================================================================
// FUNÇÕES DE INTERFACE COM O SERVIDOR WEB (CORE 0 <-> MAILBOX <-> CORE 1)
// =====================================================================================
bool estaExecutandoEnsaio() {
  return (currentState == STATE_TEST_RUNNING || currentState == STATE_TEST_STOPPING);
}

const char* obterEstadoFsmString() {
  if (currentState == STATE_TEST_RUNNING || currentState == STATE_TEST_STOPPING) return "EXECUTANDO";
  if (currentState == STATE_EMERGENCY_STOP) return sensorWatchdogFalha ? "E-STOP (SENSOR)" : "E-STOP";
  if (currentState == STATE_TEST_FINISHED) return "CONCLUIDO";
  return "PRONTA";
}

const char* obterModoAtivoString() {
  if (modoObsatAtivo) return "OBSAT";
  if (currentCustomMode == MODE_RAMPA) return "RAMPA";
  if (currentCustomMode == MODE_RANDOM) return "RANDOM";
  return "FIXA";
}

void solicitarInicioViaWeb(const String &modo, int freq, int duracao) {
  portENTER_CRITICAL(&webCmdMux);
  if (pendingWebCmd != WCMD_ESTOP) {
    pendingWebCmd = WCMD_START;
    strncpy(pendingWebMode, modo.c_str(), sizeof(pendingWebMode) - 1);
    pendingWebMode[sizeof(pendingWebMode) - 1] = '\0';
    pendingWebFreq = freq;
    pendingWebTime = duracao;
  }
  portEXIT_CRITICAL(&webCmdMux);
}

void solicitarEstopViaWeb() {
  portENTER_CRITICAL(&webCmdMux);
  pendingWebCmd = WCMD_ESTOP; // E-STOP sempre tem prioridade máxima
  portEXIT_CRITICAL(&webCmdMux);
}

void solicitarResetViaWeb() {
  portENTER_CRITICAL(&webCmdMux);
  if (pendingWebCmd != WCMD_ESTOP) {
    pendingWebCmd = WCMD_RESET;
  }
  portEXIT_CRITICAL(&webCmdMux);
}

void processarComandosWebPendentes() {
  WebCmdType cmd = WCMD_NONE;
  char modoLocal[12];
  int freqLocal = 230;
  int timeLocal = 60;

  portENTER_CRITICAL(&webCmdMux);
  cmd = pendingWebCmd;
  if (cmd != WCMD_NONE) {
    pendingWebCmd = WCMD_NONE;
    if (cmd == WCMD_START) {
      strncpy(modoLocal, pendingWebMode, sizeof(modoLocal));
      freqLocal = pendingWebFreq;
      timeLocal = pendingWebTime;
    }
  }
  portEXIT_CRITICAL(&webCmdMux);

  if (cmd == WCMD_NONE) return;

  if (cmd == WCMD_ESTOP) {
    acionarParadaEmergencia(false);
    return;
  }

  if (cmd == WCMD_RESET) {
    int p = freqController.corteEmergenciaImediato();
    esc.writeMicroseconds(p);
    pulsoAtualPWM = p;
    sensorWatchdogFalha = false;
    currentState = STATE_MENU_MAIN;
    precisaAtualizarLCD = true;
    Serial.println("\n[SISTEMA] Bancada rearmada via Plataforma Web (STATE_MENU_MAIN).");
    return;
  }

  if (cmd == WCMD_START) {
    if (currentState == STATE_TEST_RUNNING || currentState == STATE_TEST_STOPPING) return;
    if (freqController.estaEmCalibracao()) {
      freqController.corteEmergenciaImediato();
      esc.writeMicroseconds(MIN_PULSE);
      pulsoAtualPWM = MIN_PULSE;
    }

    if (strcmp(modoLocal, "OBSAT") == 0) {
      modoObsatAtivo = true;
      targetFreq = 230;
      targetTimeSec = (timeLocal > 0 && timeLocal <= 300) ? timeLocal : 60;
    } else {
      modoObsatAtivo = false;
      targetFreq = constrain(freqLocal, 10, 250);
      targetTimeSec = constrain(timeLocal, 5, 300);
      if (strcmp(modoLocal, "FIXA") == 0)        currentCustomMode = MODE_FIXA;
      else if (strcmp(modoLocal, "RAMPA") == 0)  currentCustomMode = MODE_RAMPA;
      else if (strcmp(modoLocal, "RANDOM") == 0) currentCustomMode = MODE_RANDOM;
    }
    iniciarEnsaio(true);
  }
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
  writeRegister(ADXL345_DATA_FORMAT, 0x0B);   // Escala full-res +/- 16g (3.90625 mg/LSB)
  // ANTI-ALIASING: ODR = 800 Hz (BW analógica interna = 400 Hz < Nyquist 500 Hz @ fs=1000 Hz)
  writeRegister(ADXL345_BW_RATE, 0x0D);
}

inline bool lerAmostraADXL345(int16_t &xRaw, int16_t &yRaw, int16_t &zRaw) {
  Wire.beginTransmission(ADXL345_ADDR);
  Wire.write(ADXL345_DATAX0);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((uint8_t)ADXL345_ADDR, (uint8_t)6) < 6) return false;

  xRaw = (int16_t)(Wire.read() | (Wire.read() << 8));
  yRaw = (int16_t)(Wire.read() | (Wire.read() << 8));
  zRaw = (int16_t)(Wire.read() | (Wire.read() << 8));
  return true;
}

// =====================================================================================
// 4. CAMADA DE ENTRADA DO JOYSTICK (NÃO-BLOQUEANTE, SEM DELAY E COM HISTERESE)
// =====================================================================================
JoyAction lerJoystick() {
  if (!joystickHabilitado) {
    return ACT_NONE;
  }

  unsigned long agoraMs = millis();
  if (agoraMs - timerJoystickMs < 40) {
    return ACT_NONE;
  }
  timerJoystickMs = agoraMs;

  int x = analogRead(PIN_JOY_X);
  int y = analogRead(PIN_JOY_Y);
  bool swPressed = (digitalRead(PIN_JOY_SW) == LOW);

  if (swPressed && !swLocked) {
    swLocked = true;
    return ACT_CLICK;
  } else if (!swPressed) {
    swLocked = false;
  }

  if (joyLocked) {
    if (x > JOY_THRESHOLD_LOW + 300 && x < JOY_THRESHOLD_HIGH - 300 &&
        y > JOY_THRESHOLD_LOW + 300 && y < JOY_THRESHOLD_HIGH - 300) {
      joyLocked = false;
    }
    return ACT_NONE;
  }

  if (x > JOY_THRESHOLD_HIGH) { joyLocked = true; return ACT_RIGHT; }
  if (x < JOY_THRESHOLD_LOW)  { joyLocked = true; return ACT_LEFT;  }
  if (y > JOY_THRESHOLD_HIGH) { joyLocked = true; return ACT_DOWN;  }
  if (y < JOY_THRESHOLD_LOW)  { joyLocked = true; return ACT_UP;    }

  return ACT_NONE;
}

// =====================================================================================
// 5. FORMATAÇÃO VISUAL E GERENCIADOR DO DISPLAY LCD (16x2 — EXACT 16 COLS)
// =====================================================================================
void formatarLinhaParametros(int f, int t, char* out, size_t maxLen) {
  char tStr[10];
  if (t < 60) {
    snprintf(tStr, sizeof(tStr), "%2d s", t);
  } else {
    float m = t / 60.0f;
    snprintf(tStr, sizeof(tStr), "%3.1fmin", m);
  }
  snprintf(out, maxLen, " %3dHz | %-7s", f, tStr);
}

void atualizarTelaLCD() {
  char buffer[17];

  if (freqController.estaEmCalibracao()) {
    lcd.setCursor(0, 0);
    snprintf(buffer, sizeof(buffer), "CAL PWM: %4dus ", pulsoAtualPWM);
    lcd.print(buffer);

    lcd.setCursor(0, 1);
    snprintf(buffer, sizeof(buffer), " %5.1fHz  %4.2fg ", freqMedidaHz, acelPicoG);
    lcd.print(buffer);
    precisaAtualizarLCD = false;
    return;
  }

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
      lcd.setCursor(0, 0); lcd.print(" 230Hz | 1.0min ");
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
      snprintf(buffer, sizeof(buffer), "%cFreq:< %3dHz > ", focusRow == 0 ? '>' : ' ', (int)targetFreq);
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
        snprintf(buffer, sizeof(buffer), "%cTemp:< %2d seg> ", focusRow == 0 ? '>' : ' ', (int)targetTimeSec);
      } else {
        snprintf(buffer, sizeof(buffer), "%cTemp:<%4.1fmin> ", focusRow == 0 ? '>' : ' ', targetTimeSec / 60.0f);
      }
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
      snprintf(buffer, sizeof(buffer), "T:%3ds [%s] %s",
               (int)remainingTimeSec,
               disparadoViaWeb ? "WEB" : "IHM",
               freqController.estaTravadoEmRegime() ? "OK " : "   ");
      lcd.print(buffer);

      lcd.setCursor(0, 1);
      snprintf(buffer, sizeof(buffer), " %5.1fHz  %4.2fg ", freqMedidaHz, acelPicoG);
      lcd.print(buffer);
      break;

    case STATE_TEST_STOPPING:
      lcd.setCursor(0, 0); lcd.print("DESACELERANDO...");
      lcd.setCursor(0, 1);
      snprintf(buffer, sizeof(buffer), " %5.1fHz  %4dus", freqMedidaHz, (int)pulsoAtualPWM);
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
// 6. CONTROLE DE MOTOR, SETPOINT CONTÍNUO E SEGURANÇA (CORE 1)
// =====================================================================================
float calcularSetpointDinamico(float elapsedSec) {
  if (modoObsatAtivo || currentCustomMode == MODE_FIXA) {
    return (float)targetFreq;
  }
  if (currentCustomMode == MODE_RAMPA) {
    float dur = (float)max(1, (int)targetTimeSec);
    float t70 = dur * 0.70f;
    if (elapsedSec <= t70) {
      return 20.0f + ((float)targetFreq - 20.0f) * (elapsedSec / t70);
    } else {
      float t30 = dur * 0.30f;
      float tempoDescida = elapsedSec - t70;
      float sp = (float)targetFreq * (1.0f - (tempoDescida / t30));
      return (sp > 0.0f) ? sp : 0.0f;
    }
  }
  // MODE_RANDOM
  return (float)patamaresRandom[indiceRandomAtual];
}

void acionarParadaEmergencia(bool falhaSensor) {
  int p = freqController.corteEmergenciaImediato();
  esc.writeMicroseconds(p);
  pulsoAtualPWM = p;
  sensorWatchdogFalha = falhaSensor;
  currentState = STATE_EMERGENCY_STOP;
  precisaAtualizarLCD = true;
  Serial.println(falhaSensor
    ? "\n[WATCHDOG] FALHA DE LEITURA DO ADXL345! CORTE IMEDIATO DE PWM (1000 us)."
    : "\n[ALERTA] PARADA DE EMERGENCIA ACIONADA! CORTE IMEDIATO (1000 us).");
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
  tempoNoPatamar = 0;
  indiceRandomAtual = 0;
  sensorWatchdogFalha = false;
  timerSemSinalSensor = millis();
  inicioEnsaioMs = millis();

  float spInicial = calcularSetpointDinamico(0.0f);
  setpointDinamicoHz = spInicial;

  fftEstimator.resetTudo();
  freqController.iniciarEnsaio(spInicial);
  pulsoAtualPWM = freqController.obterPulsoAplicado();
  esc.writeMicroseconds(pulsoAtualPWM);

  // Prepara os buffers em RAM para gravar a série temporal e a janela 1 kHz p/ FFT
  dataRecorder.iniciarGravacao(obterModoAtivoString(), targetFreq, targetTimeSec);

  currentState = STATE_TEST_RUNNING;
  timerEnsaioSegundo = millis();
  timerSlewRateMs = millis();
  tempoUltimaJanelaMs = millis();
  ultimoRefreshLcdMs = 0;
  atualizarTelaLCD();
  timerAmostraSensor = micros();

  Serial.printf("\n[ENSAIO] Iniciado | Modo=%s | Alvo=%dHz | Duracao=%ds | SlewUp=%.1fus/s | FF=%s\n",
                obterModoAtivoString(), (int)targetFreq, (int)targetTimeSec,
                SLEW_UP_US_PER_S, USE_FEEDFORWARD_TABLE ? "ON" : "OFF");
}

// Executada 1x por janela FFT concluída (~256 ms / ~3,9 Hz) — perfeitamente sincronizada com a medição!
void processarMalhaControleJanela(float elapsedSec, float dtJanelaSec, const SpectralWindowResult &spec) {
  if (currentState != STATE_TEST_RUNNING) return;

  // 1. Setpoint Dinâmico Contínuo
  setpointDinamicoHz = calcularSetpointDinamico(elapsedSec);
  bool isRamp = (!modoObsatAtivo && currentCustomMode == MODE_RAMPA);

  // 2. Watchdog de Sensor compatível com a rampa suave (só vigia acima da zona de partida)
  if (watchdogSensorHabilitado && pulsoAtualPWM >= (START_PULSE + 40) && freqMedidaHz <= 3.0f) {
    if (millis() - timerSemSinalSensor > 2500) {
      acionarParadaEmergencia(true);
      return;
    }
  } else {
    timerSemSinalSensor = millis();
  }

  // 3. Atualização 2-DOF (Feedforward + PI suave em float + Anti-Windup + Deadband com Histerese)
  freqController.atualizarMalha(setpointDinamicoHz, freqMedidaHz, dtJanelaSec, isRamp);

  // 4. Telemetria estruturada via Serial para análise e sintonia fina na bancada
  Serial.printf("[CTRL] t=%5.1fs | SP=%5.1f | FFT=%5.1f | Filt=%5.1f | PWM=%4d (tgt %6.1f) | Z=%4.2fg | %s\n",
                elapsedSec,
                setpointDinamicoHz,
                spec.freqRawHz,
                spec.freqFiltradaHz,
                (int)pulsoAtualPWM,
                freqController.obterPulsoAlvoFloat(),
                spec.gzPeakG,
                freqController.estaTravadoEmRegime() ? "LOCK" : "TRACK");
}

// =====================================================================================
// 7. MODO DE CALIBRAÇÃO ASSISTIDA VIA MONITOR SERIAL (NÃO-BLOQUEANTE)
// =====================================================================================
void executarLinhaSerial(const char *linha) {
  // Remove espaços iniciais
  while (*linha == ' ' || *linha == '\t') linha++;
  if (*linha == '\0') return;

  // Parada de emergência / interrupção instantânea por Serial
  if (strcasecmp(linha, "s") == 0 || strcasecmp(linha, "stop") == 0) {
    if (freqController.estaEmCalibracao()) {
      int p = freqController.corteEmergenciaImediato();
      esc.writeMicroseconds(p);
      pulsoAtualPWM = p;
      precisaAtualizarLCD = true;
      Serial.println("[CAL] Calibracao encerrada. Motor em 1000 us.");
    } else if (currentState == STATE_TEST_RUNNING || currentState == STATE_TEST_STOPPING) {
      acionarParadaEmergencia(false);
    } else {
      Serial.println("[SERIAL] Bancada ja parada (1000 us).");
    }
    return;
  }

  // Comando de calibração segura: CAL <pwm_us> (ex: CAL 1120) — só fora de ensaio ativo
  if (strncasecmp(linha, "cal", 3) == 0) {
    if (currentState == STATE_TEST_RUNNING || currentState == STATE_TEST_STOPPING) {
      Serial.println("[CAL] Erro: aguarde o fim do ensaio ou envie 'S' para parar.");
      return;
    }
    int pwmReq = atoi(linha + 3);
    if (pwmReq <= MIN_PULSE) {
      int p = freqController.corteEmergenciaImediato();
      esc.writeMicroseconds(p);
      pulsoAtualPWM = p;
      currentState = STATE_MENU_MAIN;
      precisaAtualizarLCD = true;
      Serial.println("[CAL] Calibracao finalizada (1000 us).");
      return;
    }
    if (pwmReq < START_PULSE || pwmReq > MAX_PULSE_SEG) {
      Serial.printf("[CAL] Informe PWM entre %d e %d us (ou 1000 para parar).\n", START_PULSE, MAX_PULSE_SEG);
      return;
    }
    if (currentState == STATE_EMERGENCY_STOP) {
      sensorWatchdogFalha = false;
      currentState = STATE_MENU_MAIN;
    }
    if (!freqController.estaEmCalibracao()) {
      fftEstimator.resetTudo();
      timerSlewRateMs = millis();
      tempoUltimaJanelaMs = millis();
    }
    freqController.iniciarCalibracaoManual(pwmReq);
    precisaAtualizarLCD = true;
    Serial.printf("[CAL] Rampa suave (%.1f us/s) iniciada para PWM=%d us. Envie 'S' para parar.\n",
                  SLEW_UP_US_PER_S, pwmReq);
    return;
  }

  if (strcasecmp(linha, "help") == 0 || strcmp(linha, "?") == 0) {
    Serial.println("\n--- COMANDOS SERIAIS DE CALIBRACAO (115200 baud) ---");
    Serial.println("  CAL 1120  -> Acelera suavemente para 1120 us e exibe Freq FFT real");
    Serial.println("  CAL 1000  -> Para calibracao");
    Serial.println("  S / STOP  -> Parada imediata de emergencia (1000 us)");
    Serial.println("----------------------------------------------------");
  }
}

void processarComandosSerial() {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    // Tecla de espaço isolada fora de comando também corta imediatamente por segurança
    if (c == ' ' && serialLineLen == 0) {
      executarLinhaSerial("s");
      continue;
    }
    if (c == '\r' || c == '\n') {
      if (serialLineLen > 0) {
        serialLineBuf[serialLineLen] = '\0';
        executarLinhaSerial(serialLineBuf);
        serialLineLen = 0;
      }
    } else if (serialLineLen < sizeof(serialLineBuf) - 1) {
      serialLineBuf[serialLineLen++] = c;
    }
  }
}

// =====================================================================================
// 8. SETUP E INICIALIZAÇÃO
// =====================================================================================
void setup() {
  Serial.begin(115200);
  delay(500);

  Serial.println("\n=======================================================");
  Serial.println("  BANCADA DE VIBRACAO OBSAT - FIRMWARE WEB v4.0        ");
  Serial.println("  FFT Real-Time + Controle 2-DOF + Slew-Rate Limiter   ");
  Serial.println("  Equipe Ad Astra • IFSC Campus Florianopolis          ");
  Serial.println("=======================================================");

  // 1. Configuração I2C na ESP32 (400 kHz Fast-Mode — Placa 08/09: SDA=26, SCL=25)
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

  // 4. Inicialização do ADXL345 (ODR = 800 Hz / BW = 400 Hz) e Estimador FFT
  initADXL345();
  fftEstimator.init();
  freqController.resetParado();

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
  Serial.println("[DICA] Envie 'HELP' no Monitor Serial para calibracao assistida (CAL <pwm>).");
  currentState = STATE_MENU_MAIN;
  atualizarTelaLCD();

  timerAmostraSensor = micros();
  tempoUltimaJanelaMs = millis();
  timerSlewRateMs = millis();
}

// =====================================================================================
// 9. LOOP PRINCIPAL NO CORE 1 (TEMPO REAL ESTRITO: SENSOR, FFT, ESC E IHM LCD)
// =====================================================================================
void loop() {
  // -----------------------------------------------------------------------------------
  // TAREFA 0: Processar Comandos Pendentes da Plataforma Web (Mailbox) e Serial
  // -----------------------------------------------------------------------------------
  processarComandosWebPendentes();
  processarComandosSerial();

  // -----------------------------------------------------------------------------------
  // TAREFA 1: Amostragem Inercial Contínua a 1 kHz (ADXL345 — sem drift acumulativo)
  // -----------------------------------------------------------------------------------
  unsigned long agoraUs = micros();
  if ((long)(agoraUs - timerAmostraSensor) >= 1000) {
    if ((long)(agoraUs - timerAmostraSensor) >= 5000) {
      timerAmostraSensor = agoraUs;
    } else {
      timerAmostraSensor += 1000;
    }

    int16_t xRaw = 0, yRaw = 0, zRaw = 0;
    if (lerAmostraADXL345(xRaw, yRaw, zRaw)) {
      // Grava amostra bruta a 1 kHz para a FFT pós-ensaio (1024 pts no navegador)
      if (currentState == STATE_TEST_RUNNING) {
        float elapsedSec = (millis() - inicioEnsaioMs) / 1000.0f;
        dataRecorder.registrarAmostra1kHz(zRaw, elapsedSec);
      }

      // Acumula na janela de 256 amostras da FFT em tempo real (~256 ms)
      if (fftEstimator.adicionarAmostra(xRaw, yRaw, zRaw)) {
        unsigned long agoraMs = millis();
        float dtJanelaSec = (agoraMs - tempoUltimaJanelaMs) / 1000.0f;
        if (dtJanelaSec < 0.10f || dtJanelaSec > 1.0f) dtJanelaSec = 0.256f;
        tempoUltimaJanelaMs = agoraMs;

        // TAREFA 2: Processamento Espectral FFT Radix-2 + Picos Triaxiais
        SpectralWindowResult spec = fftEstimator.processarJanela();
        freqMedidaHz = spec.freqFiltradaHz;
        curGX        = spec.gxPeakG;
        curGY        = spec.gyPeakG;
        acelPicoG    = spec.gzPeakG;

        // TAREFA 3: Malha de Controle sincronizada 1:1 com a janela FFT
        if (currentState == STATE_TEST_RUNNING) {
          float elapsedSec = (agoraMs - inicioEnsaioMs) / 1000.0f;
          dataRecorder.registrarPontoTemporal(elapsedSec, freqMedidaHz, curGX, curGY, acelPicoG);
          processarMalhaControleJanela(elapsedSec, dtJanelaSec, spec);
        } else if (freqController.estaEmCalibracao()) {
          Serial.printf("[CAL] PWM=%4dus (alvo %.0f) | FFT=%5.1fHz | Filt=%5.1fHz | Z=%4.2fg | Spec=%4.2fg\n",
                        (int)pulsoAtualPWM,
                        freqController.obterPulsoAlvoFloat(),
                        spec.freqRawHz,
                        spec.freqFiltradaHz,
                        spec.gzPeakG,
                        spec.peakSpecAmpG);
        }

        // TAREFA 6A: Atualização do LCD SOMENTE ENTRE JANELAS (zero perda de amostra I2C!)
        bool emOperacaoAtiva = (currentState == STATE_TEST_RUNNING ||
                                currentState == STATE_TEST_STOPPING ||
                                freqController.estaEmCalibracao());
        if (emOperacaoAtiva &&
            !dataRecorder.estaCapturandoJanelaLimpa() &&
            (agoraMs - ultimoRefreshLcdMs >= 500)) {
          atualizarTelaLCD();
          ultimoRefreshLcdMs = millis();
          // Ressincroniza relógio de 1 kHz após o tempo de escrita do LCD (~12 ms)
          timerAmostraSensor = micros();
        }
      }
    }
  }

  // -----------------------------------------------------------------------------------
  // TAREFA 3B: Atuador com Slew-Rate Limiter a 50 Hz (20 ms — anti-pico de corrente)
  // -----------------------------------------------------------------------------------
  unsigned long agoraMs = millis();
  if (agoraMs - timerSlewRateMs >= 20) {
    float dtSlewSec = (agoraMs - timerSlewRateMs) / 1000.0f;
    if (dtSlewSec > 0.1f) dtSlewSec = 0.02f;
    timerSlewRateMs = agoraMs;

    if (currentState == STATE_TEST_RUNNING ||
        currentState == STATE_TEST_STOPPING ||
        freqController.estaEmCalibracao()) {
      int novoPulso = freqController.atualizarSlewRate(dtSlewSec);
      if (novoPulso != pulsoAtualPWM) {
        pulsoAtualPWM = novoPulso;
        esc.writeMicroseconds(pulsoAtualPWM);
      }

      if (currentState == STATE_TEST_STOPPING && freqController.paradaSuaveConcluida()) {
        esc.writeMicroseconds(MIN_PULSE);
        pulsoAtualPWM = MIN_PULSE;
        currentState = STATE_TEST_FINISHED;
        finishSel = 0;
        precisaAtualizarLCD = true;
        Serial.println("[SISTEMA] Ensaio concluido e motor desacelerado suavemente (1000 us).");
      }
    }
  }

  // -----------------------------------------------------------------------------------
  // TAREFA 4: Cronômetro de Ensaio e Dinâmica de Patamares (a cada 1 segundo)
  // -----------------------------------------------------------------------------------
  if (currentState == STATE_TEST_RUNNING && (millis() - timerEnsaioSegundo >= 1000)) {
    timerEnsaioSegundo += 1000;
    if (remainingTimeSec > 0) {
      remainingTimeSec--;
    }

    if (!modoObsatAtivo && currentCustomMode == MODE_RANDOM && remainingTimeSec > 0) {
      tempoNoPatamar++;
      if (tempoNoPatamar >= 5) {
        tempoNoPatamar = 0;
        indiceRandomAtual = (indiceRandomAtual + 1) % 7;
        float novoSp = (float)patamaresRandom[indiceRandomAtual];
        setpointDinamicoHz = novoSp;
        freqController.notificarTrocaPatamar(novoSp);
      }
    }

    if (remainingTimeSec <= 0) {
      // Encerramento normal: desaceleração suave (~1-1,5s) sem tranco elétrico/mecânico
      freqController.iniciarParadaSuave();
      currentState = STATE_TEST_STOPPING;
      Serial.println("[ENSAIO] Tempo esgotado. Iniciando desaceleracao suave ate 1000 us...");
    }
  }

  // -----------------------------------------------------------------------------------
  // TAREFA 5: Varredura de Entradas do Joystick (Não-Bloqueante) e Navegação na FSM
  // -----------------------------------------------------------------------------------
  JoyAction acao = lerJoystick();

  if (currentState == STATE_TEST_RUNNING || currentState == STATE_TEST_STOPPING) {
    if (acao != ACT_NONE) {
      acionarParadaEmergencia(false);
    }
  } else if (freqController.estaEmCalibracao()) {
    if (acao != ACT_NONE) {
      int p = freqController.corteEmergenciaImediato();
      esc.writeMicroseconds(p);
      pulsoAtualPWM = p;
      precisaAtualizarLCD = true;
      Serial.println("[CAL] Calibracao interrompida pelo joystick (1000 us).");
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
  // TAREFA 6B: Atualização de Hardware do LCD em Menus / Estados Parados (Sob Demanda)
  // -----------------------------------------------------------------------------------
  if (precisaAtualizarLCD &&
      currentState != STATE_TEST_RUNNING &&
      currentState != STATE_TEST_STOPPING &&
      !freqController.estaEmCalibracao()) {
    atualizarTelaLCD();
  }
}
