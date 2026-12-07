/*
 * IoT-Based Wearable Emergency Alert Band (ESP32 + NEO-6M GPS + Blynk)
 * TIET Capstone Project, CPG 79
 *
 * Behaviour:
 *  - Long press (>= 1 s, debounced) on the emergency button raises a Blynk event.
 *  - If a valid, recent GPS fix exists, a Google Maps link is included.
 *  - If not, an alert stating "location unavailable" is still sent (fail-operational).
 *  - A 30 s lockout prevents repeated alerts.
 *
 * Copy secrets.h.example to secrets.h and fill in your own values.
 */

#include "secrets.h"   // BLYNK_TEMPLATE_ID, BLYNK_TEMPLATE_NAME, BLYNK_AUTH_TOKEN, WIFI_SSID, WIFI_PASS

#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <TinyGPS++.h>

// ---- Pin assignments (see docs: Table 4.1) ----
const int BUTTON_PIN = 4;    // active-low, INPUT_PULLUP
const int LED_PIN    = 2;
const int BUZZER_PIN = 15;

// ---- Timing configuration ----
const unsigned long DEBOUNCE_MS    = 50;
const unsigned long HOLD_MS        = 1000;
const unsigned long LOCKOUT_MS     = 30000;
const unsigned long MAX_FIX_AGE_MS = 10000;

HardwareSerial gpsSerial(2);   // UART2: RX=GPIO16, TX=GPIO17
TinyGPSPlus gps;

int lastRaw = HIGH, stableState = HIGH;
unsigned long tChange = 0, tPress = 0, tLastAlert = 0;
bool lockoutInit = false;

void beep(int ms) {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(ms);
  digitalWrite(BUZZER_PIN, LOW);
}

bool locationAvailable() {
  return gps.location.isValid() && gps.location.age() < MAX_FIX_AGE_MS;
}

void sendAlert() {
  beep(100);
  if (locationAvailable()) {
    double lat = gps.location.lat(), lon = gps.location.lng();
    String link = "https://maps.google.com/?q=" + String(lat, 6) + "," + String(lon, 6);
    Blynk.virtualWrite(V0, lat);
    Blynk.virtualWrite(V1, lon);
    Blynk.virtualWrite(V2, link);
    Blynk.virtualWrite(V3, "ALERT SENT");
    Blynk.logEvent("emergency_alert", "Wearer needs help! Location: " + link);
  } else {
    Blynk.virtualWrite(V3, "NO GPS");
    Blynk.logEvent("emergency_alert", "Wearer needs help! Location UNAVAILABLE (no GPS fix).");
  }
  beep(400);
}

// Time-based debounce + minimum hold time + re-trigger lockout.
// Returns true exactly once per valid emergency press.
bool buttonValidPress() {
  int raw = digitalRead(BUTTON_PIN);
  if (raw != lastRaw) { tChange = millis(); lastRaw = raw; }

  if ((millis() - tChange) > DEBOUNCE_MS && raw != stableState) {
    stableState = raw;
    if (stableState == LOW) tPress = millis();
  }

  if (stableState == LOW && (millis() - tPress) >= HOLD_MS) {
    if (!lockoutInit || (millis() - tLastAlert) >= LOCKOUT_MS) {
      tLastAlert = millis();
      lockoutInit = true;
      return true;
    }
  }
  return false;
}

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  gpsSerial.begin(9600, SERIAL_8N1, 16, 17);
  Blynk.begin(BLYNK_AUTH_TOKEN, WIFI_SSID, WIFI_PASS);   // connects Wi-Fi + cloud
  Blynk.virtualWrite(V3, "IDLE");
}

void loop() {
  if (!Blynk.connected()) Blynk.connect(3000);   // bounded reconnect attempt
  Blynk.run();
  while (gpsSerial.available()) gps.encode(gpsSerial.read());
  digitalWrite(LED_PIN, Blynk.connected());
  if (buttonValidPress()) sendAlert();
}
