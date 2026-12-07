#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_ADXL345_U.h>

Adafruit_ADXL345_Unified accel = Adafruit_ADXL345_Unified(12345);

const unsigned long JANELA_MS = 500; // Tempo de amostragem para medir amplitude

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22); // Pinos I2C padrão do ESP32 (SDA = 21, SCL = 22)

  if (!accel.begin()) {
    Serial.println("ERRO: ADXL345 nao encontrado! Verifique os fios SDA, SCL, VCC e GND.");
    while (1);
  }

  // Faixa de ±2g oferece a maior sensibilidade para diagnóstico de vibração/movimento
  accel.setRange(ADXL345_RANGE_2_G);
  accel.setDataRate(ADXL345_DATARATE_100_HZ);

  Serial.println("=== Diagnostico ADXL345 Iniciado ===");
  Serial.println("Unidade: m/s^2 | Amplitude = Max - Min na janela de 500ms\n");
}

void loop() {
  float minX = 999, maxX = -999;
  float minY = 999, maxY = -999;
  float minZ = 999, maxZ = -999;

  sensors_event_t event;
  unsigned long inicio = millis();

  // Coleta amostras durante 500 ms para capturar picos e vales
  while (millis() - inicio < JANELA_MS) {
    accel.getEvent(&event);

    if (event.acceleration.x < minX) minX = event.acceleration.x;
    if (event.acceleration.x > maxX) maxX = event.acceleration.x;

    if (event.acceleration.y < minY) minY = event.acceleration.y;
    if (event.acceleration.y > maxY) maxY = event.acceleration.y;

    if (event.acceleration.z < minZ) minZ = event.acceleration.z;
    if (event.acceleration.z > maxZ) maxZ = event.acceleration.z;

    delay(10); // ~100 amostras por segundo
  }

  float ampX = maxX - minX;
  float ampY = maxY - minY;
  float ampZ = maxZ - minZ;

  // Exibe a última leitura e a amplitude de cada eixo
  Serial.print("Atual -> X: "); Serial.print(event.acceleration.x, 2);
  Serial.print(" | Y: "); Serial.print(event.acceleration.y, 2);
  Serial.print(" | Z: "); Serial.println(event.acceleration.z, 2);

  Serial.print("Amplitude (Pico-a-Pico) -> dX: "); Serial.print(ampX, 2);
  Serial.print(" | dY: "); Serial.print(ampY, 2);
  Serial.print(" | dZ: "); Serial.print(ampZ, 2);
  Serial.println(" m/s^2");
  Serial.println("--------------------------------------------------");
}
