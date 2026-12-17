#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP32Servo.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDR 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
Servo wingServo;

const int PIN_POT_ANGLE = 34;
const int PIN_POT_SPEED = 35;
const int PIN_BTN_BRAKE = 25;
const int PIN_BTN_DRS   = 26;
const int PIN_SERVO     = 18;
const int PIN_LED_BRAKE = 27;
const int PIN_LED_DRS   = 14;

const int WING_MIN_DEG = 2;
const int WING_MID_DEG = 24;
const int WING_MAX_DEG = 42;

const int SERVO_DRS_DEG    = 75;
const int SERVO_CRUISE_DEG = 116;
const int SERVO_BRAKE_DEG  = 155;

unsigned long lastOledUpdate = 0;

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BTN_BRAKE, INPUT_PULLUP);
  pinMode(PIN_BTN_DRS,   INPUT_PULLUP);
  pinMode(PIN_LED_BRAKE, OUTPUT);
  pinMode(PIN_LED_DRS,   OUTPUT);

  wingServo.setPeriodHertz(50);
  wingServo.attach(PIN_SERVO, 500, 2400);

  Wire.begin(21, 22);
  if (display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(10, 25);
    display.println("ACTIVE AERO READY");
    display.display();
  }
}

void loop() {
  bool brakeActive = (digitalRead(PIN_BTN_BRAKE) == LOW);
  bool drsActive   = (digitalRead(PIN_BTN_DRS) == LOW);
  int speedKmh = map(analogRead(PIN_POT_SPEED), 0, 4095, 0, 320);

  int targetWingDeg = WING_MID_DEG;
  int targetServoDeg = SERVO_CRUISE_DEG;
  const char* modeText = "AUTO AERO";

  if (brakeActive) {
    targetWingDeg = WING_MAX_DEG;
    targetServoDeg = SERVO_BRAKE_DEG;
    modeText = "AIRBRAKE";
    digitalWrite(PIN_LED_BRAKE, HIGH);
    digitalWrite(PIN_LED_DRS, LOW);
  } else if (drsActive) {
    targetWingDeg = WING_MIN_DEG;
    targetServoDeg = SERVO_DRS_DEG;
    modeText = "DRS ACTIVE";
    digitalWrite(PIN_LED_BRAKE, LOW);
    digitalWrite(PIN_LED_DRS, HIGH);
  } else {
    targetWingDeg = map(speedKmh, 0, 320, WING_MID_DEG, WING_MIN_DEG);
    targetServoDeg = map(speedKmh, 0, 320, SERVO_CRUISE_DEG, SERVO_DRS_DEG);
    digitalWrite(PIN_LED_BRAKE, LOW);
    digitalWrite(PIN_LED_DRS, LOW);
  }

  wingServo.write(targetServoDeg);

  if (millis() - lastOledUpdate >= 100) {
    lastOledUpdate = millis();
    display.clearDisplay();
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.print(modeText);
    display.setCursor(74, 0);
    display.print(speedKmh);
    display.print(" km/h");
    display.drawLine(0, 12, 127, 12, SSD1306_WHITE);
    display.setCursor(0, 24);
    display.setTextSize(2);
    display.print(targetWingDeg);
    display.print(" deg");
    display.display();
  }
}
