#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT22.h>

// === Константы ===
const uint8_t LCD_ADDRESS = 0x27;
const uint8_t LCD_COLUMNS = 16;
const uint8_t LCD_ROWS = 2;
const uint8_t DHT_PIN = 2;
const uint8_t BUTTON_PIN = A3;

const unsigned long DEBOUNCE_DELAY = 50;
const unsigned long TEMP_UPDATE_INTERVAL = 5000;
const unsigned long DATE_UPDATE_INTERVAL = 2000;

// === Объекты ===
LiquidCrystal_I2C lcd(LCD_ADDRESS, LCD_COLUMNS, LCD_ROWS);
DHT22 dht(DHT_PIN);

// === Переменные состояния ===
bool currentScreen = false; // false = DateTime, true = Temp
bool lastButtonState = HIGH;
bool buttonLock = false;
bool screenJustChanged = false;
unsigned long lastDebounceTime = 0;
unsigned long lastUpdateTime = 0;

void setup() {
  Serial.begin(9600);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  lcd.init();
  lcd.backlight();
  lcd.print("Init...");
  Serial.println("[INIT] LCD initialized");
  delay(600);
  lcd.clear();
}

// === Отображение температуры и влажности ===
void showTemperatureHumidity() {
  float temperature = dht.getTemperature();
  float humidity = dht.getHumidity();

  Serial.println("[SCREEN] Temperature & Humidity");
  Serial.print("  Temp: "); Serial.print(temperature); Serial.println(" C");
  Serial.print("  Humidity: "); Serial.print(humidity); Serial.println(" %");

  lcd.print("Vlaznost="); lcd.print(humidity, 1); lcd.print(" %");
  lcd.setCursor(0, 1);
  lcd.print("Temp="); lcd.print(temperature, 1); lcd.print(" C");
}

// === Заглушка для даты и времени ===
void showDateTime() {
  Serial.println("[SCREEN] DateTime (simulated)");

  // Получаем время с момента запуска
  unsigned long ms = millis();
  unsigned long seconds = ms / 1000;
  unsigned long minutes = (seconds / 60) % 60;
  unsigned long hours = (seconds / 3600) % 24;

  // Форматируем строку времени
  char timeBuffer[16];
  sprintf(timeBuffer, "%02lu:%02lu:%02lu", hours, minutes, seconds % 60);

  lcd.setCursor(0, 0);
  lcd.print("Time:");
  lcd.setCursor(6, 0);
  lcd.print(timeBuffer);

  lcd.setCursor(0, 1);
  lcd.print("No module");
}


// === Обработка кнопки с антидребезгом ===
void handleButton() {
  bool reading = digitalRead(BUTTON_PIN);

  if (reading != lastButtonState) {
    lastDebounceTime = millis();
    Serial.print("[BUTTON] State changed: ");
    Serial.println(reading == LOW ? "PRESSED" : "RELEASED");
  }

  if ((millis() - lastDebounceTime) > DEBOUNCE_DELAY) {
    if (lastButtonState == LOW && !buttonLock) {
      buttonLock = true;
      currentScreen = !currentScreen;
      screenJustChanged = true;
      lcd.clear();
      lastUpdateTime = millis(); // сброс таймера
      Serial.print("[STATE] Switched to: ");
      Serial.println(currentScreen ? "Temp" : "DateTime");
    }
  }

  if (reading == HIGH) {
    buttonLock = false;
  }

  lastButtonState = reading;
}

// === Главный цикл ===
void loop() {
  handleButton();

  unsigned long currentTime = millis();
  unsigned long interval = currentScreen ? TEMP_UPDATE_INTERVAL : DATE_UPDATE_INTERVAL;

  if (screenJustChanged) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print(currentScreen ? "Temp Mode" : "DateTime Mode");
    Serial.println("[SCREEN] Switched, waiting for next update...");
    screenJustChanged = false;
    lastUpdateTime = currentTime;
    return;
  }

  if (currentTime - lastUpdateTime >= interval) {
    lastUpdateTime = currentTime;
    lcd.clear();
    if (currentScreen) {
      showTemperatureHumidity();
    } else {
      showDateTime();
    }
  }
}
