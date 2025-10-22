#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <DHT.h>
#include <ArduinoJson.h>

#define LCD_SDA 4
#define LCD_SCL 5

#define BUZZER_PIN 0
#define LED_TEMP_LOW 13
#define LED_TEMP_HIGH 15
#define LED_GAS_MOD 14
#define LED_GAS_HIGH 12

#define DHT_PIN 2
#define MQ2_ANALOG_PIN A0

#define DHTTYPE DHT22

LiquidCrystal_I2C lcd(0x27, 16, 2);
DHT dht(DHT_PIN, DHTTYPE);
ESP8266WebServer server(80);

const char* ssid = "HararePoly";
const char* password = "HararePoly";

float temperature = NAN;
float humidity = NAN;
int gasConcentration = 0;

unsigned long lastLCDSwitch = 0;
int lcdDisplayState = 0;

unsigned long previousMillisTempLow = 0;
unsigned long previousMillisTempHigh = 0;
unsigned long previousMillisGasMod = 0;
unsigned long previousMillisGasHigh = 0;
unsigned long previousMillisBuzzer = 0;

const long blinkInterval = 500;
const long buzzerInterval = 200;

bool buzzerState = false;

unsigned long wifiCheckMillis = 0;
const unsigned long wifiCheckInterval = 30000; // 30 sec check

void setup() {
  Serial.begin(115200);
  Wire.begin(LCD_SDA, LCD_SCL);
  lcd.init();
  lcd.backlight();
  dht.begin();

  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_TEMP_LOW, OUTPUT);
  pinMode(LED_TEMP_HIGH, OUTPUT);
  pinMode(LED_GAS_MOD, OUTPUT);
  pinMode(LED_GAS_HIGH, OUTPUT);

  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(LED_TEMP_LOW, LOW);
  digitalWrite(LED_TEMP_HIGH, LOW);
  digitalWrite(LED_GAS_MOD, LOW);
  digitalWrite(LED_GAS_HIGH, LOW);

  connectToWiFi();

  server.on("/", []() {
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.send(200, "text/plain", "The API relay started successfully");
  });

  server.on("/fetchReadings", []() {
    server.sendHeader("Access-Control-Allow-Origin", "*");
    StaticJsonDocument<200> doc;
    doc["temp"] = isnan(temperature) ? -999 : temperature;
    doc["humid"] = isnan(humidity) ? -999 : humidity;
    doc["smoke"] = gasConcentration;

    String json;
    serializeJson(doc, json);
    server.send(200, "application/json", json);
  });

  server.onNotFound([]() {
    server.sendHeader("Access-Control-Allow-Origin", "*");
    server.send(404, "text/plain", "Not found");
  });

  server.begin();
}

void loop() {
  server.handleClient();

  unsigned long now = millis();

  // Check WiFi connection every 30 seconds and reconnect if disconnected
  if (WiFi.status() != WL_CONNECTED && now - wifiCheckMillis > wifiCheckInterval) {
    wifiCheckMillis = now;
    Serial.println("Lost WiFi connection. Reconnecting...");
    connectToWiFi();
  }

  // Read temperature and humidity - force new read only every 2 seconds
  static unsigned long lastReadMillis = 0;
  if (now - lastReadMillis > 2000) {
    lastReadMillis = now;
    float newTemp = dht.readTemperature();
    float newHum = dht.readHumidity();
    int newGas = analogRead(MQ2_ANALOG_PIN);

    if (!isnan(newTemp)) temperature = newTemp;
    else Serial.println("Temperature reading failed");

    if (!isnan(newHum)) humidity = newHum;
    else Serial.println("Humidity reading failed");

    gasConcentration = newGas;
  }

  updateLEDs();
  updateLCD();
}

void connectToWiFi() { lcd.clear();
  lcd.print("NICOLE RUTENDO");
  lcd.setCursor(0, 1);
  lcd.print("MADHOVI");
  delay(5000);
  lcd.clear();
  lcd.print("HARARE NETWORK");
  lcd.setCursor(0, 1);
  lcd.print(ssid);
  delay(5000);
 lcd.clear();
  lcd.print("NETWORK KEY :");
  lcd.setCursor(0, 1);
  lcd.print(password);
  delay(5000);
 lcd.clear();
  lcd.print("POTENTIAL FIRE");
  lcd.setCursor(0, 1);
  lcd.print("INDICATOR");
  delay(5000);
 lcd.clear();
  lcd.print("INSTALL THIS SYS");
  lcd.setCursor(0, 1);
  lcd.print("IN YOUR BUILDING");
  delay(5000);
 lcd.clear();
  lcd.print("BY HRE POLY");
  lcd.setCursor(0, 1);
  lcd.print("2025");
  delay(5000);
 lcd.clear();
  lcd.print("HARARE NETWORK");
  lcd.setCursor(0, 1);
  lcd.print("Connecting ...");

  WiFi.mode(WIFI_STA);
  WiFi.disconnect(true); // Disconnect first
  delay(100);
  WiFi.begin(ssid, password);
  WiFi.setAutoReconnect(true);
  WiFi.persistent(true);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  lcd.clear();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println();
    Serial.print("WiFi connected: ");
    Serial.println(WiFi.localIP());
    lcd.print("Connected IP:");
    lcd.setCursor(0, 1);
    lcd.print(WiFi.localIP());
  } else {
    Serial.println("Failed to connect to WiFi");
    lcd.print("WiFi connect");
    lcd.setCursor(0, 1);
    lcd.print("failed");
  }
}

void updateLEDs() {
  unsigned long currentMillis = millis();

  // Temperature LEDs blinking logic
  if (!isnan(temperature) && temperature < 28.0) {
    togglePin(LED_TEMP_LOW, previousMillisTempLow);
  } else {
    digitalWrite(LED_TEMP_LOW, LOW);
  }

  if (!isnan(temperature) && temperature > 35.0) {
    togglePin(LED_TEMP_HIGH, previousMillisTempHigh);
  } else {
    digitalWrite(LED_TEMP_HIGH, LOW);
  }

  // Buzzer beeping if temperature above 38
  if (!isnan(temperature) && temperature > 38.0) {
    if (currentMillis - previousMillisBuzzer >= buzzerInterval) {
      previousMillisBuzzer = currentMillis;
      buzzerState = !buzzerState;
      digitalWrite(BUZZER_PIN, buzzerState ? HIGH : LOW);
    }
  } else {
    digitalWrite(BUZZER_PIN, LOW);
    buzzerState = false;
  }

  // Gas LEDs logic
  if (gasConcentration < 0) {
    togglePin(LED_GAS_MOD, previousMillisGasMod);
    digitalWrite(LED_GAS_HIGH, LOW);
  } else if (gasConcentration > 400) {
    togglePin(LED_GAS_HIGH, previousMillisGasHigh);
    digitalWrite(LED_GAS_MOD, LOW);
    digitalWrite(BUZZER_PIN, HIGH); // Also buzzer on high gas concentration
  } else {
    digitalWrite(LED_GAS_MOD, LOW);
    digitalWrite(LED_GAS_HIGH, LOW);
    if (!(temperature > 38.0)) {
      digitalWrite(BUZZER_PIN, LOW);
    }
  }
}

void togglePin(uint8_t pin, unsigned long &previousMillis) {
  unsigned long currentMillis = millis();
  if (currentMillis - previousMillis > blinkInterval) {
    previousMillis = currentMillis;
    digitalWrite(pin, !digitalRead(pin));
  }
}

void updateLCD() {
  unsigned long currentMillis = millis();
  if (currentMillis - lastLCDSwitch > 2000) {
    lastLCDSwitch = currentMillis;
    lcd.clear();

    switch (lcdDisplayState) {
      case 0:
        lcd.print("Temp: ");
        if (!isnan(temperature)) {
          lcd.print(temperature, 1);
          lcd.print((char)223);
          lcd.print("C");
        } else {
          lcd.print("Error");
        }
        break;
      case 1:
        lcd.print("IP: ");
        lcd.setCursor(0, 1);
        lcd.print(getLocalIPAddress());
        break;
      case 2:
        lcd.print("SMOKE + FGAS MIX");
        lcd.setCursor(0, 1);
        lcd.print(gasConcentration);
        break;
    }

    lcdDisplayState++;
    if (lcdDisplayState > 2) lcdDisplayState = 0;
  }
}

String getLocalIPAddress() {
  if (WiFi.status() == WL_CONNECTED) {
    return WiFi.localIP().toString();
  }
  return "No IP";
}
