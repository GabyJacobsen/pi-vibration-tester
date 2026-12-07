#include <Arduino.h>

// Pinos recomendados (ADC1 do ESP32, não dão conflito com Wi-Fi)
const int PIN_VRX = 34;
const int PIN_VRY = 35;
const int PIN_SW  = 32;

// Limites de zona morta (ADC do ESP32 vai de 0 a 4095, centro ~1950-2048)
const int LIMITE_BAIXO = 1000;
const int LIMITE_ALTO  = 3000;

void setup() {
  Serial.begin(115200);
  
  // INPUT_PULLUP é essencial pois o botão SW fecha contato com o GND
  pinMode(PIN_SW, INPUT_PULLUP);
  
  Serial.println("=== Diagnostico Joystick KY-023 Iniciado ===");
}

void loop() {
  int valX = analogRead(PIN_VRX);
  int valY = analogRead(PIN_VRY);
  bool botaoApertado = (digitalRead(PIN_SW) == LOW);

  String dirHorizontal = "Centro";
  String dirVertical   = "Centro";

  // Verifica eixo X (se estiver invertido na sua montagem, troque Esquerda por Direita)
  if (valX < LIMITE_BAIXO) {
    dirHorizontal = "Esquerda";
  } else if (valX > LIMITE_ALTO) {
    dirHorizontal = "Direita";
  }

  // Verifica eixo Y (se estiver invertido na sua montagem, troque Cima por Baixo)
  if (valY < LIMITE_BAIXO) {
    dirVertical = "Cima";
  } else if (valY > LIMITE_ALTO) {
    dirVertical = "Baixo";
  }

  // Exibe os valores brutos (útil para achar falha nos potenciômetros) e a direção
  Serial.print("X: "); Serial.print(valX);
  Serial.print(" ("); Serial.print(dirHorizontal); Serial.print(")");
  
  Serial.print(" | Y: "); Serial.print(valY);
  Serial.print(" ("); Serial.print(dirVertical); Serial.print(")");
  
  Serial.print(" | Botao: ");
  Serial.println(botaoApertado ? "APERTADO" : "Solto");

  delay(200);
}
