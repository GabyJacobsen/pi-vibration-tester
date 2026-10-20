#include <ESP32Servo.h>

const int ESC_PIN = 18;       // GPIO conectado ao fio de sinal do ESC
const int NEUTRAL_PULSE = 1500; // 1500 us = Neutro (Motor parado na ESC bidirecional)
const int MAX_FORWARD   = 2000; // 2000 us = Rotação máxima para frente
const int MAX_REVERSE   = 1000; // 1000 us = Rotação máxima para trás

Servo esc;
int pulsoAtual = NEUTRAL_PULSE;

void setup() {
  Serial.begin(115200);
  delay(1500);

  Serial.println("\n==============================================");
  Serial.println("  CONTROLE DE BANCADA - ESC BIDIRECIONAL     ");
  Serial.println("==============================================");

  ESP32PWM::allocateTimer(0);
  esc.setPeriodHertz(50);
  esc.attach(ESC_PIN, MAX_REVERSE, MAX_FORWARD);

  // ROTINA DE ARMAMENTO PARA ESC BIDIRECIONAL: PONTO NEUTRO EM 1500 us
  Serial.println("[STATUS] Enviando sinal de Neutro (1500 us) para armamento...");
  esc.writeMicroseconds(NEUTRAL_PULSE);
  
  Serial.println("[AVISO] Ligue a fonte de 12V agora, caso ainda esteja desligada.");
  Serial.println("[STATUS] Aguardando os bipes de reconhecimento do neutro...");
  delay(4000); // Aguarda confirmação sonora do ESC

  Serial.println("[OK] ESC BIDIRECIONAL ARMADO E PRONTO!");
  exibirAjuda();
}

void loop() {
  if (Serial.available() > 0) {
    char c = Serial.read();

    if (c == '+' || c == '=') {
      ajustarPulso(pulsoAtual + 20); // Acelera um passo para frente
    } 
    else if (c == '-' || c == '_') {
      ajustarPulso(pulsoAtual - 20); // Diminui passo
    } 
    else if (c == 's' || c == 'S' || c == ' ') {
      paradaEmergencia();            // Volta para o neutro (1500 us)
    } 
    else if (isDigit(c)) {
      String input = String(c) + Serial.readStringUntil('\n');
      int valor = input.toInt();
      
      // Digitar de 0 a 100 aplica a rotação para FRENTE (1500 a 2000 us)
      if (valor >= 0 && valor <= 100) {
        int novoPulso = map(valor, 0, 100, NEUTRAL_PULSE, MAX_FORWARD);
        ajustarPulso(novoPulso);
      } 
      // Permite digitar diretamente o valor em microssegundos se desejado (ex: 1550)
      else if (valor >= 1000 && valor <= 2000) {
        ajustarPulso(valor);
      } else {
        Serial.println("[ERRO] Digite uma porcentagem entre 0 e 100 (frente).");
      }
    }
  }
}

void ajustarPulso(int alvo) {
  alvo = constrain(alvo, 1000, 2000);
  
  if (alvo > pulsoAtual) {
    for (int p = pulsoAtual; p <= alvo; p += 5) {
      esc.writeMicroseconds(p);
      delay(15);
    }
  } else {
    for (int p = pulsoAtual; p >= alvo; p -= 5) {
      esc.writeMicroseconds(p);
      delay(15);
    }
  }

  pulsoAtual = alvo;
  
  Serial.print(">> Pulso PWM: ");
  Serial.print(pulsoAtual);
  Serial.print(" us | ");
  
  if (pulsoAtual == NEUTRAL_PULSE) {
    Serial.println("Estado: NEUTRO (Parado)");
  } else if (pulsoAtual > NEUTRAL_PULSE) {
    int pct = map(pulsoAtual, NEUTRAL_PULSE, MAX_FORWARD, 0, 100);
    Serial.print("FRENTE: ");
    Serial.print(pct);
    Serial.println(" %");
  } else {
    int pct = map(pulsoAtual, NEUTRAL_PULSE, MAX_REVERSE, 0, 100);
    Serial.print("RÉ: ");
    Serial.print(pct);
    Serial.println(" %");
  }
}

void paradaEmergencia() {
  esc.writeMicroseconds(NEUTRAL_PULSE);
  pulsoAtual = NEUTRAL_PULSE;
  Serial.println("\n[PARADA] Motor travado no ponto neutro (1500 us)!");
}

void exibirAjuda() {
  Serial.println("----------------------------------------------");
  Serial.println("COMANDOS DO MONITOR SERIAL:");
  Serial.println("  '+'       : Aumenta aceleracao para frente");
  Serial.println("  '-'       : Reduz aceleracao");
  Serial.println("  '0 a 100' : % para FRENTE (0 = parado em 1500us)");
  Serial.println("  's' / ESPACO : PARADA DE EMERGENCIA (Neutro)");
  Serial.println("----------------------------------------------\n");
}