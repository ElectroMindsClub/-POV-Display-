#include <WiFi.h>
#include <WebServer.h>

const char* apSSID = "ESP32_AP";
const char* apPassword = "";

// Texte à afficher en POV
String povText = "HELLO";

// Variables WiFi (non utilisées ici mais prêtes)
String userSSID = "grine";
String userPassword = "excnDV82";

// Serveur Web
WebServer server(80);

// Broches LED et capteur Hall
const int pins[] = {5, 2, 18, 25, 23, 33, 17, 32, 27, 13, 21, 22, 15}; 
const int rows = 13;
const int charHeight = 13;
const int charWidth = 5;
const int HALL_SENSOR_PIN = 19;

// Décalage du texte (microsecondes)
int shiftOffset = 50;

// Variables pour synchronisation avec le capteur Hall
volatile bool sync_signal = false;
volatile unsigned long lastHallTime = 0;
unsigned long debounceDelay = 50;

// Police de caractères (A-Z)
const unsigned char font[26][5] = {
  {0x0E, 0x11, 0x11, 0x11, 0x0E}, // A
  {0x1F, 0x15, 0x15, 0x15, 0x0A}, // B
  {0x0E, 0x11, 0x11, 0x11, 0x0A}, // C
  {0x1F, 0x11, 0x11, 0x11, 0x0E}, // D
  {0x1F, 0x15, 0x15, 0x15, 0x11}, // E
  {0x1F, 0x05, 0x05, 0x05, 0x01}, // F
  {0x0E, 0x11, 0x11, 0x15, 0x1C}, // G
  {0x1F, 0x04, 0x04, 0x04, 0x1F}, // H
  {0x00, 0x11, 0x1F, 0x11, 0x00}, // I
  {0x08, 0x10, 0x11, 0x0F, 0x01}, // J
  {0x1F, 0x04, 0x06, 0x09, 0x11}, // K
  {0x1F, 0x10, 0x10, 0x10, 0x10}, // L
  {0x1F, 0x02, 0x04, 0x02, 0x1F}, // M
  {0x1F, 0x02, 0x04, 0x08, 0x1F}, // N
  {0x0E, 0x11, 0x11, 0x11, 0x0E}, // O
  {0x1F, 0x09, 0x09, 0x09, 0x06}, // P
  {0x0E, 0x11, 0x15, 0x09, 0x16}, // Q
  {0x1F, 0x09, 0x09, 0x09, 0x16}, // R
  {0x12, 0x15, 0x15, 0x15, 0x09}, // S
  {0x01, 0x01, 0x1F, 0x01, 0x01}, // T
  {0x0F, 0x10, 0x10, 0x10, 0x0F}, // U
  {0x07, 0x08, 0x10, 0x08, 0x07}, // V
  {0x1F, 0x08, 0x04, 0x08, 0x1F}, // W
  {0x11, 0x0A, 0x04, 0x0A, 0x11}, // X
  {0x03, 0x04, 0x18, 0x04, 0x03}, // Y
  {0x11, 0x19, 0x15, 0x13, 0x11}  // Z
};

// Affichage d'un caractère en POV
void Display(char ch) {  
  if (ch < 'A' || ch > 'Z') return;
  ch -= 'A';

  for (int i = 0; i < charWidth; i++) {  
    byte colonne = font[ch][i];

    for (int j = 0; j < charHeight; j++) {
      digitalWrite(pins[j], bitRead(colonne, j));
    }

    delayMicroseconds(1000);  

    for (int j = 0; j < rows; j++) {
      digitalWrite(pins[j], LOW);
    }
  }

  delayMicroseconds(1000);  
}

// Interruption du capteur Hall
void IRAM_ATTR hallInterrupt() {
  unsigned long currentMillis = millis();
  if (currentMillis - lastHallTime > debounceDelay) {
    sync_signal = true;
    lastHallTime = currentMillis;
  }
}

// Page web pour entrer du texte
void handleRoot() {
    String html = "<!DOCTYPE html><html><head><meta charset='UTF-8'>"
                  "<title>POV Display</title></head><body>"
                  "<h2>Entrer du texte pour l'affichage POV</h2>"
                  "<form action='/display' method='POST'>"
                  "Texte: <input type='text' name='text'><br><br>"
                  "<input type='submit' value='Envoyer'>"
                  "</form></body></html>";
    server.send(200, "text/html", html);
}

// Réception du texte envoyé via formulaire
void handleDisplay() {
    if (server.hasArg("text")) {
        povText = server.arg("text");
        povText.toUpperCase(); 
        server.send(200, "text/plain", "Texte mis à jour : " + povText);
    } else {
        server.send(400, "text/plain", "⚠️ Paramètre manquant !");
    }
}

void setup() {
    Serial.begin(115200);

    // Configuration des broches LED
    for (int i = 0; i < rows; i++) {
        pinMode(pins[i], OUTPUT);
        digitalWrite(pins[i], LOW);
    }

    pinMode(HALL_SENSOR_PIN, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(HALL_SENSOR_PIN), hallInterrupt, FALLING);

    // Lancement du point d'accès WiFi
    WiFi.softAP(apSSID, apPassword);
    Serial.println("Adresse IP : " + WiFi.softAPIP().toString());
    Serial.println("WiFi AP démarré : " + String(apSSID));

    server.on("/", handleRoot);
    server.on("/display", HTTP_POST, handleDisplay);
    server.begin();
}

void loop() {
    server.handleClient();

    if (sync_signal) {
        sync_signal = false;
        // Décalage pour modifier la position du texte
        delayMicroseconds(shiftOffset);

        Serial.println("Affichage POV : " + povText);
        for (int i = 0; i < povText.length(); i++) {
            Display(povText[i]);
        }
    }
}