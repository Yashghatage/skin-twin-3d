// ESP32 classic (ESP32-WROOM-32) capacitive skin calibration
// USB serial JSON stream for Chrome/Edge Web Serial dashboard.
// Keep hands/objects away during startup and whenever recalibrating.
#include <Arduino.h>

// Remapped according to observed physical electrode positions.
// E1<-old E5, E4<-old E1, E5<-old E7, E7<-old E4.
const uint8_t PINS[9] = {2, 15, 12, 32, 4, 13, 33, 14, 27};
const bool ENABLED[9] = {true,true,true,true,true,true,true,true,true}; // All nine electrodes enabled
const int CAL_SAMPLES = 100;
const unsigned long SAMPLE_PERIOD_MS = 100;
float baseline[9] = {0};
float filtered[9] = {0};
const float FILTER_ALPHA = 0.30f;
unsigned long lastSample = 0;
String command;

void calibrate() {
  // Reset filters and average exactly CAL_SAMPLES readings.
  for (int i=0;i<9;i++) {baseline[i]=0;filtered[i]=0;}
  for (int k=0;k<CAL_SAMPLES;k++) {
    for (int i=0;i<9;i++) if (ENABLED[i]) baseline[i] += touchRead(PINS[i]);
    delay(10);
  }
  for (int i=0;i<9;i++) if (ENABLED[i]) baseline[i] /= float(CAL_SAMPLES);
  for (int i=0;i<9;i++) if (ENABLED[i]) filtered[i] = baseline[i];
  Serial.println("{\"event\":\"calibrated\"}");
}

void setup() {
  Serial.begin(115200);
  delay(1200);
  Serial.println("{\"event\":\"starting\",\"message\":\"Keep hands away during calibration\"}");
  delay(1800);
  calibrate();
}

void loop() {
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c=='\n' || c=='\r') {
      command.trim();
      if (command == "CAL") {
        Serial.println("{\"event\":\"calibrating\"}");
        delay(800); // remove hands before calibration
        calibrate();
      }
      command = "";
    } else if (command.length()<24) command += c;
  }
  if (millis()-lastSample < SAMPLE_PERIOD_MS) return;
  lastSample = millis();
  Serial.print("{\"t\":"); Serial.print(millis());
  Serial.print(",\"raw\":[");
  int raw[9];
  for (int i=0;i<9;i++) {
    if (i) Serial.print(',');
    if (!ENABLED[i]) {raw[i]=0;Serial.print("null");continue;}
    raw[i]=touchRead(PINS[i]);
    Serial.print(raw[i]);
    filtered[i] = FILTER_ALPHA*raw[i] + (1-FILTER_ALPHA)*filtered[i];
  }
  Serial.print("],\"base\":[");
  for (int i=0;i<9;i++) {if (i) Serial.print(','); if (ENABLED[i]) Serial.print(baseline[i],2);else Serial.print("null");}
  Serial.print("],\"pct\":[");
  for (int i=0;i<9;i++) {
    if (i) Serial.print(',');
    if (!ENABLED[i] || baseline[i] <= 0) {Serial.print("null");continue;}
    float pct = 100.0f*(baseline[i]-filtered[i])/baseline[i];
    Serial.print(pct,2);
  }
  Serial.println("]}");
}
