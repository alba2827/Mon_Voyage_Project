# Mon Voyage en France 📖🎵

An ESP32-powered *Le Petit Prince* book companion that discovers modern French music and literary quotes using the Gemini API. It displays each pairing alongside a dynamically generated Spotify QR code on a 2.42" OLED screen embedded in the cover, and connects to your phone as a Bluetooth keyboard to save your favorite tracks with a single button press.

![Le Petit Prince ESP32 Companion](hero_front.jpg)

## Features
* **AI-Curated Pairings:** Fetches diverse, modern French tracks (pop, indie, rap, R&B) and matching short French quotes via the Gemini API.
* **Live QR Code Generation:** Renders a scannable Spotify search QR code directly on the 128x64 OLED display.
* **Bluetooth "Ghost Keyboard":** Connects to your phone via BLE to type out liked songs and Spotify links into any notes app, character-by-character, without dropping keystrokes.
* **Media Control & Auto-Refresh:** Skip to a new track/quote on demand (also sending a media "Next Track" command over Bluetooth) or let it refresh automatically every 24 hours.
* **Resilient API Handling:** Includes automatic retry logic for temporary server errors (`503`) and a rate-limit guard (`429`) to protect your API quota.

## Hardware & Architecture

![Hardware Assembly and Wiring Diagram](architecture_diagram.jpg)

* **Microcontroller:** ESP32 DevKit
* **Display:** 2.42" SSD1309 OLED (128x64, 4-wire SPI, yellow monochrome)
* **Controls:** 2x Tactile Push Buttons (Yellow = Save, Blue = Skip)
* **Enclosure:** Hollowed-out hardcover edition of *Le Petit Prince*

### Pinout
| Component | Pin (ESP32) |
| :--- | :--- |
| OLED CS | GPIO 5 |
| OLED DC | GPIO 2 |
| OLED RES | GPIO 16 |
| Save Button (Yellow) | GPIO 12 |
| Skip Button (Blue) | GPIO 13 |

## Inside the Build

| Bench Prototype | Final Book Assembly |
| :---: | :---: |
| ![Bench Prototype](prototype_wiring.jpg) | ![Inside the Book](inside_build.jpg) |

## Required Libraries
Install these via the Arduino IDE Library Manager (or GitHub):
* `U8g2`
* `ArduinoJson`
* `ESP32-BLE-Keyboard`

## Setup
1. Clone this repository and open `Mon_Voyage_Project.ino` in the Arduino IDE.
2. Duplicate `secrets.h.example` and rename the copy to `secrets.h`.
3. Add your Wi-Fi credentials and Gemini API key to `secrets.h`:
   ```cpp
   const char* SECRET_SSID = "YOUR_WIFI_SSID";
   const char* SECRET_PASS = "YOUR_WIFI_PASSWORD";
   const char* SECRET_GEMINI_KEY = "YOUR_GEMINI_API_KEY";
