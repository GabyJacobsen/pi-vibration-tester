#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Endereço comum: 0x27 (se não aparecer nada, teste 0x3F)
LiquidCrystal_I2C lcd(0x27, 16, 2);

void setup() {
  Wire.begin(26, 25); // SDA = GPIO 21, SCL = GPIO 22
  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("ESP32 + LCD 16x2");
  lcd.setCursor(0, 1);
  lcd.print("Teste OK!");
}

void loop() {
  // Nada aqui no teste inicial
}
