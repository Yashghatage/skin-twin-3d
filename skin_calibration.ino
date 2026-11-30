
// ============================================================
// PROJECT : ESP32 Capacitive Skin Sensor Calibration System
// BOARD   : ESP32-WROOM-32 (Classic ESP32)
// PURPOSE : 9-Channel Capacitive Electrode Sensing & Calibration
// OUTPUT  : JSON Data Stream via USB Serial (115200 Baud)
// DASHBOARD: Chrome / Edge Web Serial API
//
// NOTE:
// Keep hands and external objects away during startup calibration
// and whenever manual recalibration is performed.
// ============================================================

#include <Arduino.h>

// ============================================================
// 1. HARDWARE CONFIGURATION
// ============================================================

// Electrode GPIO mapping
// Remapped according to observed physical electrode positions:
// E1 <- old E5
// E4 <- old E1
// E5 <- old E7
// E7 <- old E4

const uint8_t PINS[9] = {
    2, 15, 12,
    32, 4, 13,
    33, 14, 27
};

// Enable all nine electrodes
const bool ENABLED[9] = {
    true, true, true,
    true, true, true,
    true, true, true
};

// ============================================================
// 2. CALIBRATION PARAMETERS
// ============================================================

const int CAL_SAMPLES = 100;

const unsigned long SAMPLE_PERIOD_MS = 100;

// ============================================================
// 3. SENSOR DATA VARIABLES
// ============================================================

float baseline[9] = {0};
float filtered[9] = {0};

const float FILTER_ALPHA = 0.30f;

unsigned long lastSample = 0;

String command;

// ============================================================
// 4. SENSOR CALIBRATION FUNCTION
// ============================================================

void calibrate() {

    // Reset baseline and filtered sensor values
    for (int i = 0; i < 9; i++) {
        baseline[i] = 0;
        filtered[i] = 0;
    }

    // Collect exactly CAL_SAMPLES readings
    for (int k = 0; k < CAL_SAMPLES; k++) {

        for (int i = 0; i < 9; i++) {

            if (ENABLED[i]) {
                baseline[i] += touchRead(PINS[i]);
            }
        }

        delay(10);
    }

    // Calculate average baseline
    for (int i = 0; i < 9; i++) {

        if (ENABLED[i]) {
            baseline[i] /= float(CAL_SAMPLES);
        }
    }

    // Initialize filtered values with calibrated baseline
    for (int i = 0; i < 9; i++) {

        if (ENABLED[i]) {
            filtered[i] = baseline[i];
        }
    }

    Serial.println("{\"event\":\"calibrated\"}");
}

// ============================================================
// 5. SYSTEM INITIALIZATION
// ============================================================

void setup() {

    // Initialize serial communication
    Serial.begin(115200);

    delay(1200);

    // Startup notification
    Serial.println(
        "{\"event\":\"starting\","
        "\"message\":\"Keep hands away during calibration\"}"
    );

    // Allow the sensor environment to stabilize
    delay(1800);

    // Perform initial calibration
    calibrate();
}

// ============================================================
// 6. MAIN EXECUTION LOOP
// ============================================================

void loop() {

    // --------------------------------------------------------
    // 6.1 SERIAL COMMAND HANDLING
    // --------------------------------------------------------

    while (Serial.available()) {

        char c = (char)Serial.read();

        if (c == '\n' || c == '\r') {

            command.trim();

            // Manual recalibration command
            if (command == "CAL") {

                Serial.println("{\"event\":\"calibrating\"}");

                delay(800);  // Remove hands before calibration

                calibrate();
            }

            command = "";

        } else if (command.length() < 24) {

            command += c;
        }
    }

    // --------------------------------------------------------
    // 6.2 SAMPLING INTERVAL CONTROL
    // --------------------------------------------------------

    if (millis() - lastSample < SAMPLE_PERIOD_MS) {
        return;
    }

    lastSample = millis();

    // --------------------------------------------------------
    // 6.3 RAW SENSOR DATA ACQUISITION
    // --------------------------------------------------------

    Serial.print("{\"t\":");
    Serial.print(millis());

    Serial.print(",\"raw\":[");

    int raw[9];

    for (int i = 0; i < 9; i++) {

        if (i) {
            Serial.print(',');
        }

        if (!ENABLED[i]) {

            raw[i] = 0;
            Serial.print("null");

            continue;
        }

        // Read capacitive sensor
        raw[i] = touchRead(PINS[i]);

        Serial.print(raw[i]);

        // Apply exponential moving average filter
        filtered[i] =
            FILTER_ALPHA * raw[i] +
            (1 - FILTER_ALPHA) * filtered[i];
    }

    // --------------------------------------------------------
    // 6.4 CALIBRATED BASELINE DATA
    // --------------------------------------------------------

    Serial.print("],\"base\":[");

    for (int i = 0; i < 9; i++) {

        if (i) {
            Serial.print(',');
        }

        if (ENABLED[i]) {

            Serial.print(baseline[i], 2);

        } else {

            Serial.print("null");
        }
    }

    // --------------------------------------------------------
    // 6.5 NORMALIZED SENSOR RESPONSE (PERCENTAGE)
    // --------------------------------------------------------

    Serial.print("],\"pct\":[");

    for (int i = 0; i < 9; i++) {

        if (i) {
            Serial.print(',');
        }

        if (!ENABLED[i] || baseline[i] <= 0) {

            Serial.print("null");
            continue;
        }

        // Calculate percentage change from baseline
        float pct =
            100.0f * (baseline[i] - filtered[i]) / baseline[i];

        Serial.print(pct, 2);
    }

    // --------------------------------------------------------
    // 6.6 JSON DATA TRANSMISSION
    // --------------------------------------------------------

    Serial.println("]}");
}

// ============================================================
// END OF PROGRAM
// ============================================================
