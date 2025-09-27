#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2); // a4, a5

#include <DHT22.h>
#define pinDATA 2 // Номер цифрового пина 

DHT22 dht22(pinDATA); 


void setup() {
  lcd.init();
  lcd.backlight();
  lcd.print("init...");
  Serial.begin(115200); // Serial console частота 115200
  Serial.print("init...");
  delay(600);
  lcd.clear();
}

void loop() {
  lcd.print("work...");
  float t = dht22.getTemperature();
  float h = dht22.getHumidity();
  Serial.println(dht22.debug());
  lcd.clear();
  lcd.print("Vlaznost="); lcd.print(h,1);
  lcd.setCursor(0,1);
  lcd.print("Temp="); lcd.print(t,1); lcd.print("C");
  for (int i = 5; i >= 0; i--) {
    lcd.setCursor(15, 1);
    lcd.print(i); delay(1000); // в общем раз в 5 сек обновление
  }
}
