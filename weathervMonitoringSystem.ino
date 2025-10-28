#define BLYNK_TEMPLATE_ID "TMPL6XkdOYF7A"
#define BLYNK_TEMPLATE_NAME "Weather Monitoring"
#define BLYNK_AUTH_TOKEN "QqvVLgfpY3wQMJPOLQ-rmypq4hZfjP9d"

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>



char ssid[] = "Sabbir";     // Enter your WiFi SSID
char pass[] = "19122918"; // Enter your WiFi Password

// === Pin Definitions ===
#define SENSOR_PIN 2        // IR speed sensor
#define DHTPIN 4            // DHT11
#define DHTTYPE DHT11
#define ILED 5              // IR LED of dust sensor
#define VOUT 35             // Analog pin for dust sensor
#define RAIN_PIN 34         // Digital pin for rain sensor (DO pin)

// === Constants for Dust Sensor ===
#define SYS_VOLTAGE 5000.0        // in millivolts
#define NO_DUST_VOLTAGE 400.0     // mV when no dust
#define COV_RATIO 0.2             // conversion factor ug/m3 per mV

// === Speed Sensor Variables ===
volatile int pulseCount = 0;
unsigned long prevMillis = 0;
const int pulsesPerRevolution = 4;
const float wheelCircumference = 0.08553006; // in meters
float speedKmph = 0;

// === Dust Sensor Variables ===
float density = 0, voltage = 0;
int adcvalue = 0;

// === Rain Status ===
String rainStatus = "";

// === DHT & LCD Setup ===
DHT dht(DHTPIN, DHTTYPE);
LiquidCrystal_I2C lcd(0x27, 20, 4);

// === Interrupt for Speed ===
void IRAM_ATTR pulseCounter() {
  pulseCount++;
}

// === Filter Function ===
int Filter(int m) {
  static int flag_first = 0, _buff[10], sum;
  const int _buff_max = 10;
  int i;

  if (flag_first == 0) {
    flag_first = 1;
    for (i = 0, sum = 0; i < _buff_max; i++) {
      _buff[i] = m;
      sum += _buff[i];
    }
    return m;
  } else {
    sum -= _buff[0];
    for (i = 0; i < (_buff_max - 1); i++) {
      _buff[i] = _buff[i + 1];
    }
    _buff[9] = m;
    sum += _buff[9];
    return sum / 10;
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(SENSOR_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(SENSOR_PIN), pulseCounter, FALLING);

  pinMode(ILED, OUTPUT);
  pinMode(RAIN_PIN, INPUT);

  lcd.init();
  lcd.backlight();
  dht.begin();

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);  // Connect to Blynk
}

void loop() {
  Blynk.run();  // Keep Blynk connection alive

  unsigned long currentMillis = millis();

  if (currentMillis - prevMillis >= 1000) {
    detachInterrupt(digitalPinToInterrupt(SENSOR_PIN));

    // === Speed Calculation ===
    float revPerSec = (float)pulseCount / pulsesPerRevolution;
    speedKmph = revPerSec * wheelCircumference * 3.6;

    // === DHT11 Reading ===
    float temperature = dht.readTemperature();
    float humidity = dht.readHumidity();

    // === Dust Reading ===
    digitalWrite(ILED, HIGH);
    delayMicroseconds(280);
    adcvalue = analogRead(VOUT);
    digitalWrite(ILED, LOW);

    adcvalue = Filter(adcvalue);
    voltage = (SYS_VOLTAGE / 4095.0) * adcvalue * 11;

    if (voltage >= NO_DUST_VOLTAGE) {
      density = (voltage - NO_DUST_VOLTAGE) * COV_RATIO;
    } else {
      density = 0;
    }

    // === Rain Sensor Reading ===
    int rainValue = digitalRead(RAIN_PIN);
    rainStatus = (rainValue == LOW) ? "Rain Detected" : "No Rain";

    // === Serial Monitor Output ===
    Serial.print("Speed: ");
    Serial.print(speedKmph, 2);
    Serial.println(" km/h");

    Serial.print("Temp: ");
    Serial.print(temperature);
    Serial.print(" *C  Humidity: ");
    Serial.print(humidity);
    Serial.println(" %");

    Serial.print("Dust: ");
    Serial.print(density);
    Serial.println(" ug/m3");

    Serial.print("Rain: ");
    Serial.println(rainStatus);

    // === LCD Output ===
    lcd.setCursor(0, 0);
    lcd.print("Speed:");
    lcd.print(speedKmph, 2);
    lcd.print("km/h   ");

    lcd.setCursor(0, 1);
    lcd.print("T:");
    lcd.print(temperature, 1);
    lcd.print((char)223);
    lcd.print("C H:");
    lcd.print(humidity, 1);
    lcd.print("% ");

    lcd.setCursor(0, 2);
    lcd.print("Dust:");
    lcd.print(density, 1);
    lcd.print("ug/m3 ");

    lcd.setCursor(0, 3);
    lcd.print("Rain: ");
    lcd.print(rainStatus);
    lcd.print("     ");

    // === Send Data to Blynk ===
    Blynk.virtualWrite(V0, speedKmph);
    Blynk.virtualWrite(V1, temperature);
    Blynk.virtualWrite(V2, humidity);
    Blynk.virtualWrite(V3, density);
    Blynk.virtualWrite(V4, rainStatus);

    // Reset for next reading
    pulseCount = 0;
    prevMillis = currentMillis;

    attachInterrupt(digitalPinToInterrupt(SENSOR_PIN), pulseCounter, FALLING);
  }
}
