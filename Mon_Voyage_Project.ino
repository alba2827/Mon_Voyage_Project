#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h> 
#include <U8g2lib.h>
#include <BleKeyboard.h>

#if __has_include("qrcode.h")
  #include "qrcode.h"
#endif

#if __has_include(<NetworkClientSecure.h>)
  #include <NetworkClientSecure.h>
  typedef NetworkClientSecure SecureClient;
#else
  #include <WiFiClientSecure.h>
  typedef WiFiClientSecure SecureClient;
#endif

// --- USER CONFIGURATION ---
const char* SECRET_SSID = "YOUR_WIFI_SSID";
const char* SECRET_PASS = "YOUR_WIFI_PASSWORD";
const char* SECRET_GEMINI_KEY = "YOUR_GEMINI_API_KEY";

const int GREEN_BUTTON = 12; 
const int RED_BUTTON = 13;   

unsigned long lastUpdateTimer = 0;
const unsigned long UPDATE_INTERVAL = 86400000; 

unsigned long lastRedPress = 0;
unsigned long lastGreenPress = 0;
const unsigned long DEBOUNCE_DELAY = 2000; 

BleKeyboard bleKeyboard("Mon Voyage en France", "Made with Love", 100);

U8G2_SSD1309_128X64_NONAME2_F_4W_HW_SPI u8g2(U8G2_R0, /* cs=*/ 5, /* dc=*/ 2, /* res=*/ 16);

String liveSongName = "Recherche...";
String liveArtistName = "Patientez...";
String liveSpotifyUrl = "https://spotify.com";
String currentQuote = "Chargement...";

void fetchLiveInternetPairing();
void renderScreenLayout();
void drawMultilineString(int x, int startY, int lineHeight, const String &text, int maxCharsPerLine);

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n[INIT] Starting System...");

  u8g2.begin();
  u8g2.enableUTF8Print();
  
  pinMode(GREEN_BUTTON, INPUT_PULLUP);
  pinMode(RED_BUTTON, INPUT_PULLUP);

  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(10, 40, "Connexion au Wi-Fi...");
  u8g2.sendBuffer();

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  
  int wifiAttempts = 0;
  while (WiFi.status() != WL_CONNECTED && wifiAttempts < 30) { 
    delay(500); 
    Serial.print(".");
    wifiAttempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    u8g2.clearBuffer();
    u8g2.drawStr(10, 40, "Requete Gemini...");
    u8g2.sendBuffer();
    fetchLiveInternetPairing(); 
  } else {
    currentQuote = "Mode Hors-Ligne";
    renderScreenLayout();
  }

  Serial.println("[BLE] Starting Bluetooth...");
  bleKeyboard.begin();
  lastUpdateTimer = millis(); 
}

void loop() {
  unsigned long currentMillis = millis();

  if (currentMillis - lastUpdateTimer >= UPDATE_INTERVAL) {
    if (bleKeyboard.isConnected()) {
      bleKeyboard.write(KEY_MEDIA_NEXT_TRACK);
      bleKeyboard.releaseAll();
    }
    delay(500); 
    ESP.restart(); 
  }

  // THE BLUE SKIP BUTTON (Pin 13)
  if (digitalRead(RED_BUTTON) == LOW && (currentMillis - lastRedPress > DEBOUNCE_DELAY)) {
    lastRedPress = currentMillis;
    
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.drawStr(10, 40, "Recherche Web...");
    u8g2.sendBuffer();
    
    if (bleKeyboard.isConnected()) {
      bleKeyboard.write(KEY_MEDIA_NEXT_TRACK);
      bleKeyboard.releaseAll(); 
    }
    
    delay(2000); 
    ESP.restart(); 
  }

  // THE GREEN SAVE BUTTON (Pin 12)
  if (digitalRead(GREEN_BUTTON) == LOW && (currentMillis - lastGreenPress > DEBOUNCE_DELAY)) {
    lastGreenPress = currentMillis;
    
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_7x14_tf);
    u8g2.drawStr(15, 35, "Enregistre !");
    u8g2.setFont(u8g2_font_5x8_tf);
    u8g2.drawStr(5, 52, "Saisi sur l'appareil...");
    u8g2.sendBuffer();
    
    if (bleKeyboard.isConnected()) {
      String saveText = "Liked French Track: " + liveSongName + " by " + liveArtistName + " | Link: " + liveSpotifyUrl;
      
      for (int i = 0; i < saveText.length(); i++) {
        bleKeyboard.print(saveText[i]);
        delay(15); 
      }
      
      bleKeyboard.println(); 
      delay(100); 
      bleKeyboard.releaseAll(); 
    }
    
    delay(2000);
    renderScreenLayout(); 
  }
}

void fetchLiveInternetPairing() {
  SecureClient client;
  client.setInsecure();
  HTTPClient http;
  
  String url = "https://generativelanguage.googleapis.com/v1beta/models/gemini-3.5-flash:generateContent";
  
  int httpResponseCode = -1;
  int attempts = 0;
  
  while (httpResponseCode != 200 && attempts < 3) {
    attempts++;
    if (http.begin(client, url)) {
      http.setTimeout(30000); 
      http.addHeader("Content-Type", "application/json");
      http.addHeader("x-goog-api-key", gemini_key);

      String payload = "{\"contents\":[{\"parts\":[{\"text\":\"Pick a diverse, modern popular French song (2010s or 2020s - pop, indie, rap, or R&B). Do NOT pick Edith Piaf or classics. (Random Seed: " + String(esp_random()) + "). Provide a short French quote under 35 chars. Link format exactly: https://open.spotify.com/search/Artist+Song. Return raw JSON only: {\\\"song\\\":\\\"Name\\\",\\\"artist\\\":\\\"Artist\\\",\\\"url\\\":\\\"Link\\\",\\\"quote\\\":\\\"Quote\\\"}\"}]}]}";

      httpResponseCode = http.POST(payload);

      if (httpResponseCode == 200) {
        String response = http.getString();
        JsonDocument doc; 
        DeserializationError error = deserializeJson(doc, response);

        if (!error && doc["candidates"][0]["content"]["parts"][0].containsKey("text")) {
          String rawJson = doc["candidates"][0]["content"]["parts"][0]["text"].as<String>();
          rawJson.replace("```json", "");
          rawJson.replace("```", "");
          rawJson.trim();

          JsonDocument dataDoc;
          DeserializationError dataError = deserializeJson(dataDoc, rawJson);

          if (!dataError) {
            liveSongName = dataDoc["song"].as<String>();
            liveArtistName = dataDoc["artist"].as<String>();
            liveSpotifyUrl = dataDoc["url"].as<String>();
            currentQuote = dataDoc["quote"].as<String>();
            http.end();
            client.stop();
            renderScreenLayout();
            return;
          } else {
            currentQuote = "Erreur parsing JSON";
          }
        } else {
          currentQuote = "Erreur schema Gemini";
        }
      } else if (httpResponseCode == 429) {
        // THE FIX: Catch the rate limit and instantly break the loop to protect the API key!
        currentQuote = "Limite API! Attendez 1m";
        break;
      } else {
        currentQuote = "HTTP Err: " + String(httpResponseCode);
        delay(1500); 
      }
      http.end();
      client.stop();
    } else {
      currentQuote = "Connexion SSL Impossible";
      break;
    }
  }
  renderScreenLayout();
}

void drawMultilineString(int x, int startY, int lineHeight, const String &text, int maxCharsPerLine) {
  int textLen = text.length();
  int currentPos = 0;
  int lineIndex = 0;

  while (currentPos < textLen && lineIndex < 2) {
    int chunk = min(maxCharsPerLine, textLen - currentPos);
    String line = text.substring(currentPos, currentPos + chunk);
    u8g2.setCursor(x, startY + (lineIndex * lineHeight));
    u8g2.print(line);
    currentPos += chunk;
    lineIndex++;
  }
}

void display_qr_callback(esp_qrcode_handle_t qrcode) {
  int size = esp_qrcode_get_size(qrcode);
  int scale = 1;
  int padding = 2;
  
  int qr_x = 125 - (size * scale) - (padding * 2); 
  int qr_y = 22;  

  u8g2.setDrawColor(1); 
  u8g2.drawBox(qr_x, qr_y, (size * scale) + (padding * 2), (size * scale) + (padding * 2));

  u8g2.setDrawColor(0); 
  for (int y = 0; y < size; y++) {
    for (int x = 0; x < size; x++) {
      if (esp_qrcode_get_module(qrcode, x, y)) {
        u8g2.drawBox(qr_x + padding + (x * scale), qr_y + padding + (y * scale), scale, scale);
      }
    }
  }
  
  u8g2.setDrawColor(1); 
}

void renderScreenLayout() {
  u8g2.clearBuffer();
  
  u8g2.setFont(u8g2_font_6x10_tf);
  drawMultilineString(0, 22, 10, currentQuote, 13);

  u8g2.setFont(u8g2_font_5x7_tf);
  String displaySong = "🎵 " + liveSongName;
  if (displaySong.length() > 22) displaySong = displaySong.substring(0, 20) + "..";
  u8g2.setCursor(0, 48); 
  u8g2.print(displaySong);
  
  String displayArtist = liveArtistName;
  if (displayArtist.length() > 22) displayArtist = displayArtist.substring(0, 20) + "..";
  u8g2.setCursor(0, 58); 
  u8g2.print(displayArtist);

  esp_qrcode_config_t cfg = ESP_QRCODE_CONFIG_DEFAULT();
  cfg.display_func = display_qr_callback;
  cfg.max_qrcode_version = 10;
  cfg.qrcode_ecc_level = ESP_QRCODE_ECC_LOW;
  esp_qrcode_generate(&cfg, liveSpotifyUrl.c_str());

  u8g2.sendBuffer();
}