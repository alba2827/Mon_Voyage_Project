#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h> 
#include <U8g2lib.h>
#include <BleKeyboard.h>
#include "secrets.h"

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