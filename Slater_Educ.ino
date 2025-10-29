/*
   SLATER EDUC - Contrôle d'accès RFID + API (caméra côté serveur)
*/

#include <WiFi.h>
#include <HTTPClient.h>
#include <SPI.h>
#include <MFRC522.h>
#include <ArduinoJson.h>

// ---------- CONFIG WIFI + API ----------
const char* WIFI_SSID = "STARLINK";
const char* WIFI_PASSWORD = "";
const char* API_URL = "http://192.168.1.89:8000/api/access/badge_check";  

// ---------- RFID ----------
#define SS_PIN 5
#define RST_PIN 22
MFRC522 mfrc522(SS_PIN, RST_PIN);

// ---------- LEDs + BUZZER ----------
const int ledRouge = 12;
const int ledVert  = 13;
const int Buzz     = 14;

// ---------- UTILES ----------
unsigned long lastScanTime = 0;
const unsigned long scanDelay = 1500;  // éviter double lecture

void wifiConnect() {
  if (WiFi.status() == WL_CONNECTED) return;

  Serial.print("Connexion WiFi à ");
  Serial.println(WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("✅ WiFi connecté");
    Serial.print("Adresse IP : ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("⚠️ WiFi NON connecté !");
  }
}

// Normaliser UID : enlever ':' et espaces, majuscules
String normalizeUID(byte *uid, byte uidSize) {
  String out = "";
  for (byte i = 0; i < uidSize; i++) {
    if (uid[i] < 0x10) out += "0";
    out += String(uid[i], HEX);
  }
  out.toUpperCase();
  return out;
}

// Signaux
void signalAccessGranted() {
  Serial.println("✅ Accès Autorisé");
  digitalWrite(ledVert, HIGH);
  digitalWrite(Buzz, HIGH);
  delay(500);
  digitalWrite(ledVert, LOW);
  digitalWrite(Buzz, LOW);
  delay(300);
}

void signalAccessDenied() {
  Serial.println("⛔️ Accès Refusé");
  for (int i = 0; i < 3; i++) {
    digitalWrite(ledRouge, HIGH);
    digitalWrite(Buzz, HIGH);
    delay(300);
    digitalWrite(ledRouge, LOW);
    digitalWrite(Buzz, LOW);
    delay(300);
  }
}

// Envoi UID à l’API et parse réponse JSON
bool postUidToAPI(const String &uid, String &messageOut) {
  String json = "{\"card_uid\":\"" + uid + "\"}";
  WiFiClient client;
  HTTPClient http;
  bool accessGranted = false;

  if (http.begin(client, API_URL)) {
    http.addHeader("Content-Type", "application/json");

    int httpCode = http.POST(json);  // << important : envoi simple
    if (httpCode > 0) {
      String payload = http.getString();
      Serial.print("Réponse serveur : ");
      Serial.println(payload);

      StaticJsonDocument<512> doc;
      DeserializationError error = deserializeJson(doc, payload);
      if (!error) {
        const char* status = doc["status"];
        const char* msg    = doc["message"];
        messageOut = msg ? msg : "";

        // ✅ statuts exacts du serveur
        if (status && strcmp(status, "ok") == 0) {
          accessGranted = true;
        }
      } 
      else {
        Serial.println("⚠️ Erreur parsing JSON");
        Serial.println("🔍 Debug JSON...");
        Serial.print("status = ");
        Serial.println(doc.as<String>());
        Serial.print("message = ");
        Serial.println(doc["message"].as<String>());
        messageOut = "Erreur JSON";
      }
      
    } else {
      Serial.print("Erreur HTTP : ");
      Serial.println(httpCode);
      messageOut = "Erreur HTTP";
    }
    http.end();
  } else {
    Serial.println("Impossible d'init HTTP");
    messageOut = "Erreur init HTTP";
  }

  return accessGranted;
}

// ===================================================
// SETUP
// ===================================================
void setup() {
  Serial.begin(115200);
  SPI.begin();
  mfrc522.PCD_Init();

  pinMode(ledRouge, OUTPUT);
  pinMode(ledVert, OUTPUT);
  pinMode(Buzz, OUTPUT);
  digitalWrite(ledRouge, LOW);
  digitalWrite(ledVert, LOW);
  digitalWrite(Buzz, LOW);

  wifiConnect();
  Serial.println("Lecteur RFID prêt. Approchez une carte...");
}

// ===================================================
// LOOP
// ===================================================
void loop() {
  if (WiFi.status() != WL_CONNECTED) wifiConnect();

  if (!mfrc522.PICC_IsNewCardPresent()) return;
  if (!mfrc522.PICC_ReadCardSerial()) return;

  unsigned long now = millis();
  if (now - lastScanTime < scanDelay) return;
  lastScanTime = now;

  String uidStr = normalizeUID(mfrc522.uid.uidByte, mfrc522.uid.size);
  Serial.print("🆔 UID lu : ");
  Serial.println(uidStr);

  String serverMsg;
  bool authorized = postUidToAPI(uidStr, serverMsg);

  if (authorized) {
    signalAccessGranted();
  } else {
    signalAccessDenied();
    Serial.println("Message API: " + serverMsg);
  }

  mfrc522.PICC_HaltA();
  mfrc522.PCD_StopCrypto1();
}
