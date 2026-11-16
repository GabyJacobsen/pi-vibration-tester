/**
 * ==============================================================================
 * @file    01_esc_unidirectional.cpp
 * @brief   Firmware de Controle de Bancada Vibratória - Ensaio 01 (PlatformIO)
 * @version 1.0.0 (Ensaio 01: ESC Unidirecional)
 * @target  ESP32-WROOM-32 (ESP32 Dev Module)
 * 
 * NOTA DE VERSÃO:
 * Este código corresponde à versão do primeiro ensaio de validação de bancada:
 * - Modo de Controle: ESC Unidirecional convencional (SimonK / BLHeli aero)
 * - Faixa de Pulso: 1000 us (0% / Repouso) a 2000 us (100% / ~14.000 RPM a 233 Hz)
 * - Rotina de Armamento: Sinal em 1000 us durante 3,5 segundos
 * - Código equivalente na Arduino IDE:
 *   firmware/arduino/calibration-and-tests/unidirectional/01_esc_unidirectional/01_esc_unidirectional.ino
 * ==============================================================================
 */

#include <Arduino.h>
#include <ESP32Servo.h>

// Definição dos pinos e limites do pulso PWM (padrão ESC)
const int ESC_PIN = 13;       // GPIO conectado ao sinal PWM do ESC (GPIO 13 / Pino 15 na placa)
const int MIN_PULSE = 1000;   // 1000 us = Motor parado (repouso)
const int MAX_PULSE = 2000;   // 2000 us = Rotação máxima

Servo esc;
int pulsoAtual = MIN_PULSE;

// Protótipos de funções
void ajustarPulso(int alvo);
void paradaEmergencia();
void exibirAjuda();

void setup() {
  Serial.begin(115200);
  delay(1500);

  Serial.println("\n==========================================");
  Serial.println("   VALIDAÇÃO MOTOR 1806 - BANCADA 233Hz   ");
  Serial.println("==========================================");

  // Aloca timers do ESP32 para geração do PWM a 50 Hz
  ESP32PWM::allocateTimer(0);
  esc.setPeriodHertz(50); 
  esc.attach(ESC_PIN, MIN_PULSE, MAX_PULSE);

  // ROTINA DE ARMAMENTO (ARMING SEQUENCE)
  Serial.println("[STATUS] Armando o ESC com aceleracao zero (1000 us)...");
  esc.writeMicroseconds(MIN_PULSE);
  
  Serial.println("[AVISO] Ligue a fonte de 12V agora, se ainda nao ligou.");
  Serial.println("[STATUS] Aguardando os bipes de inicializacao do ESC...");
  delay(3500); // Tempo necessário para o ESC reconhecer o neutro e bipar

  Serial.println("[OK] ESC ARMADO E PRONTO PARA TESTES!");
  exibirAjuda();
}

void loop() {
  // Leitura de comandos via Monitor Serial
  if (Serial.available() > 0) {
    char c = Serial.read();

    if (c == '+' || c == '=') {
      ajustarPulso(pulsoAtual + 25); // Incrementa ~2.5%
    } 
    else if (c == '-' || c == '_') {
      ajustarPulso(pulsoAtual - 25); // Decrementa ~2.5%
    } 
    else if (c == 's' || c == 'S' || c == ' ') {
      paradaEmergencia();            // Corte imediato
    } 
    else if (isDigit(c)) {
      // Permite digitar um percentual direto (ex: digite 20 e aperte Enter para 20%)
      String input = String(c) + Serial.readStringUntil('\n');
      int valor = input.toInt();
      
      if (valor >= 0 && valor <= 100) {
        int novoPulso = map(valor, 0, 100, MIN_PULSE, MAX_PULSE);
        ajustarPulso(novoPulso);
      } else if (valor >= 1000 && valor <= 2000) {
        ajustarPulso(valor); // Caso o usuário digite o valor em microsegundos
      } else {
        Serial.println("[ERRO] Digite uma porcentagem entre 0 e 100.");
      }
    }
  }
}

void ajustarPulso(int alvo) {
  alvo = constrain(alvo, MIN_PULSE, MAX_PULSE);
  
  // Rampa de aceleracao suave para evitar desarmar o ESC por sobrecorrente
  if (alvo > pulsoAtual) {
    for (int p = pulsoAtual; p <= alvo; p += 5) {
      esc.writeMicroseconds(p);
      delay(15);
    }
  } else {
    for (int p = pulsoAtual; p >= alvo; p -= 5) {
      esc.writeMicroseconds(p);
      delay(10);
    }
  }

  pulsoAtual = alvo;
  int pct = map(pulsoAtual, MIN_PULSE, MAX_PULSE, 0, 100);
  
  Serial.print(">> Pulso PWM: ");
  Serial.print(pulsoAtual);
  Serial.print(" us | Acelerador: ");
  Serial.print(pct);
  Serial.println(" %");
}

void paradaEmergencia() {
  esc.writeMicroseconds(MIN_PULSE);
  pulsoAtual = MIN_PULSE;
  Serial.println("\n[PARADA DE EMERGENCIA] Motor desligado imediatamente!");
}

void exibirAjuda() {
  Serial.println("------------------------------------------");
  Serial.println("COMANDOS DO MONITOR SERIAL:");
  Serial.println("  '+'       : Aumenta aceleracao em pequenos passos");
  Serial.println("  '-'       : Diminui aceleracao em pequenos passos");
  Serial.println("  '0 a 100' : Define % do acelerador (ex: digite 25 e tecle Enter)");
  Serial.println("  's' ou ESPACO : PARADA DE EMERGENCIA IMEDIATA");
  Serial.println("------------------------------------------\n");
}
