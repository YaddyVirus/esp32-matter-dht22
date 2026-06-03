/*
 * Matter Temperature & Humidity Sensor
 * Hardware: ESP32 DevKit V1 + DHT22
 * DHT22 DATA pin → GPIO4, with 4.7kΩ pull-up to 3.3V
 *
 * GitHub: https://github.com/yadullah/esp32-matter-dht22
 *
 * Arduino IDE setup (REQUIRED before flashing):
 *   Board:            "ESP32 Dev Module"
 *   Partition Scheme: "Huge APP (3MB No OTA / 1MB SPIFFS)"
 *   Erase Flash:      "Erase All Flash Before Sketch Upload"
 *
 * Library dependencies (install via Arduino Library Manager):
 *   - DHT sensor library by Adafruit
 *   - Adafruit Unified Sensor (pulled in as dependency)
 *   - ESP32 board package by Espressif ≥ 3.0.0
 *
 * NOTE: ESP32 DevKit V1 (Xtensa LX6) does NOT support BLE commissioning
 * for Matter. Wi-Fi credentials must be hardcoded below.
 *
 * Commissioning:
 *   Open Serial Monitor at 115200 baud after flashing.
 *   Scan the QR code URL or enter the manual pairing code in your home app.
 *   Supports Google Home, Apple HomeKit, and Home Assistant via Matter.
 *
 * Decommissioning:
 *   Hold the BOOT button for 10 seconds to wipe the Matter fabric.
 */

#include <Arduino.h>
#include <WiFi.h>
#include <Matter.h>
#include <DHT.h>

// ── Wi-Fi credentials (required — no BLE commissioning on ESP32) ──
const char* WIFI_SSID     = "your-ssid";      // Replace with your Wi-Fi SSID
const char* WIFI_PASSWORD = "your-password";  // Replace with your Wi-Fi password

// ── Pin & sensor configuration ─────────────────────────────
#define DHT_PIN       4       // GPIO pin connected to DHT22 DATA
#define DHT_TYPE      DHT22
#define READ_INTERVAL 30000   // ms between Matter updates (30 seconds)
// ──────────────────────────────────────────────────────────

DHT dht(DHT_PIN, DHT_TYPE);

MatterTemperatureSensor matterTemp;
MatterHumiditySensor    matterHumidity;

// Decommission button — uses onboard BOOT button
const uint8_t BUTTON_PIN      = BOOT_PIN;
uint32_t      buttonPressStart = 0;
bool          buttonWasPressed = false;

// ── Wi-Fi connection helper ────────────────────────────────
void connectWiFi() {
  Serial.printf("Connecting to Wi-Fi: %s", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.printf("\nConnected. IP: %s\n", WiFi.localIP().toString().c_str());
}

void setup() {
  Serial.begin(115200);
  delay(500);

  Serial.println("\n=== Matter DHT22 Sensor (ESP32 DevKit V1) ===");

  pinMode(BUTTON_PIN, INPUT_PULLUP);
  dht.begin();

  // Wi-Fi must be up before Matter initialises on non-C3 boards
  connectWiFi();

  // Initialise Matter endpoints before calling Matter.begin()
  matterTemp.begin();
  matterHumidity.begin();
  Matter.begin();

  if (!Matter.isDeviceCommissioned()) {
    Serial.println("\nDevice not commissioned.");
    Serial.println("Scan the QR code URL or enter the pairing code in your home app:\n");
    Serial.println(Matter.getOnboardingQRCodeUrl());
    Serial.print("\nManual pairing code: ");
    Serial.println(Matter.getManualPairingCode());
  } else {
    Serial.println("Device already commissioned — resuming.");
  }
}

void loop() {
  static uint32_t lastRead = 0;

  // ── Reconnect Wi-Fi if connection dropped ──
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi lost — reconnecting...");
    connectWiFi();
  }

  // ── Decommission: hold BOOT button for 10 seconds ──
  if (digitalRead(BUTTON_PIN) == LOW) {
    if (!buttonWasPressed) {
      buttonPressStart = millis();
      buttonWasPressed = true;
    }
    if (millis() - buttonPressStart > 10000) {
      Serial.println("Factory reset! Decommissioning Matter fabric...");
      Matter.decommission();
      buttonWasPressed = false;
    }
  } else {
    buttonWasPressed = false;
  }

  // ── Wait until commissioned and connected to Matter network ──
  if (!Matter.isDeviceCommissioned() || !Matter.isDeviceConnected()) {
    delay(200);
    return;
  }

  // ── Read sensor at configured interval ──
  if (millis() - lastRead < READ_INTERVAL) return;
  lastRead = millis();

  float humidity    = dht.readHumidity();
  float temperature = dht.readTemperature();  // Celsius

  if (isnan(humidity) || isnan(temperature)) {
    Serial.println("DHT22 read failed — check wiring and pull-up resistor.");
    return;
  }

  matterTemp.setTemperature(temperature);
  matterHumidity.setHumidity(humidity);

  Serial.printf("[%lu ms]  Temp: %.1f °C   Humidity: %.1f %%\n",
                millis(), temperature, humidity);
}
