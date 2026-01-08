#ifdef BUILD_RX

#include <Arduino.h>
#include <HTTPClient.h>
#include <RCSwitch.h>
#include <RadioLib.h>
#include <WiFi.h>

// Config
#define PIN_CS 18
#define PIN_GDO0 22
#define PIN_RST RADIOLIB_NC
#define PIN_GDO2 23

// WiFi/InfluxDB
const char *ssid = "Rin";
const char *password = "***";
const char *serverUrl = "https://***:8443/api/v3/"
                        "write_lp?db=esp32_db&no_sync=true";
const char *token = "***";

// Globals
CC1101 radio = new Module(PIN_CS, PIN_GDO0, PIN_RST, PIN_GDO2);
RCSwitch mySwitch = RCSwitch();

enum AppMode { MODE_MENU, MODE_SNIFFER, MODE_SCANNER };
AppMode currentMode = MODE_SCANNER;
bool modeInitialized = false;

float hopperList[] = {315.00, 390.00, 433.92, 868.35, 915.00};
int hopperLen = 5;

// Telemetry
void sendData(String payload) {
  if (WiFi.status() != WL_CONNECTED)
    return;
  HTTPClient http;
  http.begin(serverUrl);
  http.addHeader("Authorization", "Bearer " + String(token));
  http.addHeader("Content-Type", "text/plain");
  int httpCode = http.POST(payload);
  http.end();
}

// Scanner
float getPreciseRSSI(float freq) {
  radio.setFrequency(freq);
  radio.receiveDirect();
  float peakRSSI = -120.0;
  unsigned long windowStart = micros();
  while (micros() - windowStart < 2000) {
    float current = radio.getRSSI();
    if (current > peakRSSI)
      peakRSSI = current;
    yield();
  }
  return peakRSSI;
}

// Modes
void setupScanner() {
  Serial.println(">> Scanner Active");
  radio.reset();
  radio.begin(433.92);
  radio.setOOK(true);
  radio.setRxBandwidth(540.0);
  modeInitialized = true;
}

unsigned long lastDatabaseWrite = 0;
String scannerBuffer = "";
unsigned long long baseUnixTimeNs = 0;

// Sync time
void syncTime() {
  configTime(0, 0, "pool.ntp.org");
  struct tm timeinfo;
  while (!getLocalTime(&timeinfo)) {
    delay(500);
  }

  time_t now;
  time(&now);
  baseUnixTimeNs = (unsigned long long)now * 1000000000ULL;
}

// Scanner loop
void loopScanner() {
  for (int i = 0; i < hopperLen; i++) {
    float rssi = getPreciseRSSI(hopperList[i]);

    struct timeval tv;
    gettimeofday(&tv, NULL);

    unsigned long long timestamp =
        (unsigned long long)tv.tv_sec * 1000000000ULL +
        (unsigned long long)tv.tv_usec * 1000ULL;

    timestamp += (i * 1000);

    scannerBuffer += "spectrum,freq=" + String(hopperList[i]) +
                     " rssi=" + String(rssi) + " " + String(timestamp) + "\n";
  }

  if (millis() - lastDatabaseWrite >= 1000) {
    if (scannerBuffer.length() > 0) {
      sendData(scannerBuffer);
      scannerBuffer = "";
      lastDatabaseWrite = millis();
    }
  }
}
void setupSniffer() {
  radio.reset();
  if (radio.begin(433.92) == RADIOLIB_ERR_NONE) {
    radio.setOOK(true);
    radio.setRxBandwidth(540.0);
    radio.receiveDirect();
    mySwitch.enableReceive(digitalPinToInterrupt(PIN_GDO2));
    modeInitialized = true;
    Serial.println(">> Sniffer Active");
  }
}

void loopSniffer() {
  if (mySwitch.available()) {
    unsigned long value = mySwitch.getReceivedValue();
    if (value != 0) {
      String payload =
          "radio_captures,protocol=" + String(mySwitch.getReceivedProtocol()) +
          " value=" + String(value) +
          "u,pulse_len=" + String(mySwitch.getReceivedDelay());
      sendData(payload);
      Serial.printf("Captured: %lu\n", value);
    }
    mySwitch.resetAvailable();
  }
}

// Main
void setup() {
  Serial.begin(921600);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println(" Connected!");

  syncTime();

  pinMode(PIN_CS, OUTPUT);
  digitalWrite(PIN_CS, HIGH);
  SPI.begin(19, 21, 20, 18);
}

void loop() {
  if (Serial.available()) {
    char input = Serial.read();
    if (input == '1') {
      currentMode = MODE_SNIFFER;
      modeInitialized = false;
    }
    if (input == '2') {
      currentMode = MODE_SCANNER;
      modeInitialized = false;
    }
  }

  if (currentMode == MODE_SNIFFER) {
    if (!modeInitialized)
      setupSniffer();
    loopSniffer();
  } else if (currentMode == MODE_SCANNER) {
    if (!modeInitialized)
      setupScanner();
    loopScanner();
  }
}
#endif

#ifdef BUILD_TX
#include <Arduino.h>
#include <RCSwitch.h>
#include <RadioLib.h>

#define PIN_CS 18
#define PIN_GDO0 22
#define PIN_RST RADIOLIB_NC
#define PIN_GDO2 23

CC1101 radio = new Module(PIN_CS, PIN_GDO0, PIN_RST, PIN_GDO2);
RCSwitch mySender = RCSwitch();

void setup() {
  Serial.begin(115200);
  SPI.begin(19, 21, 20, 18);

  Serial.print(F("TX Init... "));
  int state = radio.begin(433.92);

  if (state == RADIOLIB_ERR_NONE) {
    Serial.println(F("SUCCESS"));
    radio.setOOK(true);
    radio.setOutputPower(0);
    radio.transmitDirect();

    pinMode(PIN_GDO0, OUTPUT);
    mySender.enableTransmit(PIN_GDO0);
    mySender.setProtocol(1);
    mySender.setPulseLength(500);
  } else {
    Serial.print(F("FAILED: "));
    Serial.println(state);
    while (1)
      ;
  }
}

void loop() {
  Serial.println(F("TX: Sending 1234..."));
  mySender.send(1234, 24);
  delay(3000);
}
#endif
