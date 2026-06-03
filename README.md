# ESP32 Matter Temperature & Humidity Sensor

A DIY Matter-compatible temperature and humidity sensor built with an ESP32 DevKit V1 and a DHT22 sensor. Once commissioned, it appears natively in **Google Home**, **Apple HomeKit**, and **Home Assistant** — no proprietary cloud, no bridge, no subscription.

---

## Hardware

| Component | Qty | Notes |
|---|---|---|
| ESP32 DevKit V1 | 1 | Xtensa LX6, 4MB flash |
| DHT22 sensor | 1 | Also sold as AM2302 |
| 4.7kΩ resistor | 1 | Pull-up for DHT22 data line |
| Jumper wires | 3 | |

### Wiring

| DHT22 Pin | ESP32 Pin |
|---|---|
| VCC | 3.3V |
| GND | GND |
| DATA | GPIO4 |

Place the 4.7kΩ resistor between the **DATA** pin and **3.3V**. This pull-up is required for the single-wire protocol the DHT22 uses — without it you'll get intermittent read failures.

![Wiring Diagram](wiring_diagram.png)

---

## Arduino IDE Setup

These settings are **required** before flashing. Skipping them will cause the build to fail or the device to crash on boot.

1. **Board:** `ESP32 Dev Module`  
   *(Tools → Board → ESP32 Arduino → ESP32 Dev Module)*

2. **Partition Scheme:** `Huge APP (3MB No OTA / 1MB SPIFFS)`  
   *(Tools → Partition Scheme)*  
   The Matter stack requires a 3MB application partition — it won't fit in the default scheme.

3. **Erase Flash:** `Erase All Flash Before Sketch Upload`  
   *(Tools → Erase Flash)*  
   Clears any leftover Wi-Fi credentials or Matter fabric data from previous flashes.

---

## Library Dependencies

Install these via **Tools → Manage Libraries** in Arduino IDE:

- **DHT sensor library** by Adafruit
- **Adafruit Unified Sensor** (pulled in automatically as a dependency)
- **ESP32 board package** by Espressif — version **3.0.0 or newer** required (Matter support was added in this release)

---

## Configuration

Open `esp32_matter_dht22.ino` and fill in your Wi-Fi credentials:

```cpp
const char* WIFI_SSID     = "your-ssid";
const char* WIFI_PASSWORD = "your-password";
```

Optionally adjust the sensor read interval (default: 30 seconds):

```cpp
#define READ_INTERVAL 30000  // ms
```

---

## Commissioning

1. Flash the sketch and open **Serial Monitor** at **115200 baud**
2. The device will connect to Wi-Fi and print a QR code URL and manual pairing code
3. Add it to your home app:

| Platform | Steps |
|---|---|
| **Google Home** | Add device → Matter-enabled device → scan QR code |
| **Apple HomeKit** | Add Accessory → scan QR code |
| **Home Assistant** | Settings → Devices → Add Integration → Matter |

Both temperature and humidity appear as separate entities. Matter's Multi-Admin feature lets you commission the device to multiple platforms simultaneously.

---

## Decommissioning

Hold the **BOOT button** on the ESP32 for **10 seconds**. This wipes the Matter fabric and resets the device to an uncommissioned state, ready to pair again.

---

## Known Limitations

- **No BLE commissioning** — the ESP32 DevKit V1 (Xtensa LX6) uses Bluedroid, which is incompatible with Matter's BLE commissioning (CHIPOBLE). Wi-Fi credentials must be hardcoded in the sketch. The ESP32-C3 or ESP32-S3 support BLE commissioning if that's a requirement.

- **Device shows as TEST\_VENDOR / TEST\_PRODUCT** — the vendor and product name strings are baked into the precompiled Matter binaries in the Arduino ESP32 package and cannot be changed from a sketch. You can rename the device within your home app after commissioning.

- **No OTA updates** — the Huge APP partition scheme used here leaves no room for OTA. Reflash via USB to update firmware.

---

## Tested With

- ESP32 DevKit V1 (38-pin)
- Arduino IDE 2.x
- ESP32 board package 3.0.x by Espressif
- Home Assistant (Matter integration)
