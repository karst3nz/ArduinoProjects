#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Arduino.h>

// === Константы ===
const uint8_t LCD_ADDRESS = 0x27;
const uint8_t LCD_COLUMNS = 16;
const uint8_t LCD_ROWS = 2;
const uint8_t DHT_PIN = 2;
const uint8_t BUTTON_PIN = A3;

const unsigned long DEBOUNCE_DELAY = 50;

// === Объекты ===
LiquidCrystal_I2C lcd(LCD_ADDRESS, LCD_COLUMNS, LCD_ROWS);


// === Переменные состояния ===
// --- Кнопка ---
bool lastButtonState = HIGH;
bool buttonLock = false;
bool btn_state;
unsigned long lastDebounceTime = 0;

// --- Экран ---
bool screenJustChanged = false;
unsigned long lastDraw = millis();                // Последняя отрисовка в мс
const unsigned long DrawInterval = 500;           // Интервал отрисовки
bool deathScreen = false;                         // Отрисовка экрана смерти

// --- Игрок ---
struct Point { int x; int y; };
Point HumanCoords = {0, 1};                       // Исходные координаты игрока
bool hit;
// --- Анимация ходьбы ---
bool humanWalk_anim_state = false;                // 0 - 1-ый кадр, 1 - 2-ой кадр
const unsigned long HumanWalkAnimInterval = 500;  // интервал между анимациями ходьбы
unsigned long lastHumanAnim = millis();           // последнее время анимации в мс

// --- Прыжок ---
bool isJumping = false;
unsigned long lastHumanJump = millis();           // последнее время прыжка в мс
const unsigned long HumanJumpAnimDuration = 700;  // продолжительность прыжка
const unsigned long HumanJumpAnimInterval = 500;  // интервал между анимациями (чтобы при прыжке не мерцал экран)
const unsigned long HumanJumpDuration = 700;      // сколько длится прыжок
const unsigned long HumanJumpCooldown = 1000;     // сколько ждать до следующего прыжка

// --- Обновление экрана ---
unsigned long lastUpdateTime = 0;

// --- Препяствия ---
unsigned long lastBarrierSpawn = millis();        // Последний спавн препяствий в мс
unsigned long lastBarrierMove = millis();         // Последнее передвижение препяствий в мс
unsigned long lastBarrierDraw = millis();         // Последняя отрисовка препяствий в мс
const unsigned long BarrierDrawInterval = 500;    // Интервал отрисовки препяствий
const unsigned long BarrierSpawnInterval = 5000;  // Интервал запуска генератора спавна препяствий
const unsigned long BarrierMoveInterval = 500;    // Интервал движения барьеров
struct Barrier {int x; int y; byte* sprite;};
const unsigned long MAX_BARRIERS = 100;           // Максимальное количество барьеров (в общем, а не на экране)
Barrier barrier_cords[MAX_BARRIERS];
bool barrier_active[MAX_BARRIERS];                // отслеживает, какие барьеры активны


// === Спрайты ===
// --- Игрок ---
byte human_stand[] = {B00100,B01110,B00100,B01110,B10101,B00100,B01010,B10001};
byte human_walk1[] = {B00100,B01110,B00100,B01110,B10101,B00100,B00010,B01001};
byte human_walk2[] = {B00100,B01110,B00100,B01110,B10101,B00100,B01000,B10010};
byte human_jump[] = {B10101,B01110,B00100,B01110,B00100,B00100,B01010,B10001};

// --- Препяствия ---
byte barrier_1[] = {B00001,B00101,B00101,B10101,B11111,B00100,B00100,B00100};
byte barrier_2[] = {B00100,B10100,B10101,B10101,B11111,B00100,B00100,B00100};
byte barrier_3[] = {B00100,B00101,B10101,B10101,B11111,B00100,B00100,B00100};


void setup() {
  Serial.begin(9600);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  lcd.init();
  lcd.backlight();
  lcd.print("Init Dino...");
  Serial.println("[INIT] LCD initialized");
  delay(600);
  lcd.clear();
}

void addBarrier(int x, int y, byte* barrier_sprite) {
  for (int id = 5; id < MAX_BARRIERS; id++) {
    if (!barrier_active[id]) {
      barrier_cords[id] = {x, y, barrier_sprite};
      barrier_active[id] = true;
      // Serial.print("Barrier added at ID: ");
      // Serial.println(id);
      return;
    }
  }
  Serial.println("No free barrier slots available.");
}

void updateBarrier(int id, int x, int y) {
  if (barrier_active[id]) {
    barrier_cords[id].x = x;
    barrier_cords[id].y = y;
  }
}

void removeBarrier(int id) {
  if (id >= 5 && id < MAX_BARRIERS) {
    barrier_active[id] = false;
  }
}

void printBarriers() {
  for (int i = 5; i < MAX_BARRIERS; i++) {
    if (barrier_active[i]) {
      Serial.print("ID: "); Serial.print(i);
      Serial.print(" X: "); Serial.print(barrier_cords[i].x);
      Serial.print(" Y: "); Serial.print(barrier_cords[i].y);
      Serial.println();
    }
  }
}

bool checkHit() {
  for (int i = 5; i < MAX_BARRIERS; i++) {
    if (barrier_active[i]) {
      if (HumanCoords.x == barrier_cords[i].x && HumanCoords.y == barrier_cords[i].y) {return true;}
    }
  } 
  return false;
}


byte* getRandomBarrier() {
  int r = random(3); // случайное число от 0 до 2
  switch (r) {
    case 0: return barrier_1;
    case 1: return barrier_2;
    case 2: return barrier_3;
  }
  return barrier_1; // запасной вариант
}

void genbarrier(){
  if (millis() - lastBarrierSpawn >= BarrierSpawnInterval){
    byte* barrier = getRandomBarrier();
    addBarrier(15,1, barrier);
    Serial.println();
    lastBarrierSpawn = millis();
  }
}


void BarrierCordsProccesing(){
  if (millis() - lastBarrierMove >= BarrierMoveInterval){
    for (int i = 5; i < MAX_BARRIERS; i++) {
      if (barrier_active[i]) {
        if (barrier_cords[i].x <= 0) {
          removeBarrier(i);
        } else {
          barrier_cords[i].x = barrier_cords[i].x - 1;
        }
      }
      lastBarrierMove = millis();
    }
    // printBarriers();
  }
}


void DrawAllBarriers(){
  if (millis() - lastBarrierDraw >= BarrierDrawInterval){
    for (int i = 5; i < MAX_BARRIERS; i++) {
      if (barrier_active[i]) {
        lcd.createChar(i, barrier_cords[i].sprite); 
        lcd.setCursor(barrier_cords[i].x, barrier_cords[i].y); 
        lcd.write(byte(i));
      }
    }  
  }
}

// === Обработка кнопки с антидребезгом ===
bool handleButton() {
  bool reading = digitalRead(BUTTON_PIN);
  if (reading == LOW) {return true;} else {return false;}
}
//   if (reading != lastButtonState) {
//     lastDebounceTime = millis();
//     Serial.println(String("[BUTTON] State changed: ") + (reading == LOW ? "PRESSED" : "RELEASED"));
//   }

//   if ((millis() - lastDebounceTime) > DEBOUNCE_DELAY && lastButtonState == LOW && !buttonLock) {
//     buttonLock = true;
//     screenJustChanged = true;
//     lastUpdateTime = millis();
//     lastButtonState = reading;
//     return true;
//   }

//   buttonLock = (reading == LOW);
//   lastButtonState = reading;
//   return false;
// }


void animateHuman(){
  byte* human_sprite;
  if (millis() - lastHumanAnim > HumanWalkAnimInterval){ // задержка между анимациями без delay
    humanWalk_anim_state = !humanWalk_anim_state;
    switch (humanWalk_anim_state) {
      case 0: {
        human_sprite = human_walk1;
        break;
      }
      case 1: {
        human_sprite = human_walk2;
        break;
      }
    }   
    lastHumanAnim = millis();
    lcd.createChar(0, human_sprite); 
    lcd.setCursor(HumanCoords.x, HumanCoords.y); 
    lcd.write(byte(0));
  }
}

void jumpHuman(bool no_write_last = false){
  if (millis() - lastHumanJump > HumanJumpAnimInterval){ // задержка между анимациями без delay
    lcd.createChar(1, human_jump);
    lcd.setCursor(HumanCoords.x, HumanCoords.y); 
    lcd.write(byte(1));
    if (no_write_last == true) {return;}
    lastHumanJump = millis();
  }
}  

void drawDeathScreen() {
  lcd.clear();
  lcd.print("Failed...");
  lcd.setCursor(0,1); lcd.print("Press restart");
  delay(1000000);
}

void Human(bool btn_state){
  if (btn_state == true) {
    if (millis() - lastHumanJump >= HumanJumpCooldown) {
      Serial.println("Player jumped");
      HumanCoords.y = 0;
      jumpHuman();
      isJumping = true;
    } else {
      isJumping = false;
      Serial.println("Jump on cooldown");
    }
  } else {
    if (isJumping == true && millis() - lastHumanJump <= HumanJumpDuration) {
      Serial.println("Player jumping");
      HumanCoords.y = 0;
      jumpHuman(true);
      isJumping = true;      
    } else {
      isJumping = false;
      HumanCoords.y = 1;
      animateHuman();
    }
  }
}

void DrawAllSprites(bool btn_state){
  if (millis() - lastDraw > DrawInterval){
    lcd.clear();
    Human(btn_state);
    DrawAllBarriers();
    lastDraw = millis();
  }
}


void loop() { 
  if (hit == true) {
    drawDeathScreen();
    return;
  }
  genbarrier();
  btn_state = handleButton(); 
  BarrierCordsProccesing();
  hit = checkHit();
  DrawAllSprites(btn_state);
}