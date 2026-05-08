/**
 * FES-Slug ESP32 Firmware
 *
 * Wireless sensor expansion module that communicates with FES-Host via ESP-NOW.
 * Provides additional ADC and digital inputs for environmental monitoring.
 */

#include <Arduino.h>
#include <ArduinoJson.h>
#include <esp_now.h>
#include <WiFi.h>
#include "config.h"

// ADC pin array
const uint8_t adcPins[NUM_ADC_CHANNELS] = {
    PIN_ADC_SENSOR_1, PIN_ADC_SENSOR_2,
    PIN_ADC_SENSOR_3, PIN_ADC_SENSOR_4
};

// Digital pin array
const uint8_t digitalPins[NUM_DIGITAL_INPUTS] = {
    PIN_DIGITAL_1, PIN_DIGITAL_2
};

// Sensor values
float adcValues[NUM_ADC_CHANNELS] = {0};
bool digitalValues[NUM_DIGITAL_INPUTS] = {false};

// FES-Host MAC address (broadcast by default, can be set to specific host)
uint8_t hostMacAddress[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
bool hostRegistered = false;

// ESP-NOW peer info
esp_now_peer_info_t peerInfo;

// Timing
unsigned long lastSensorRead = 0;
unsigned long lastEspNowSend = 0;
unsigned long lastLedBlink = 0;
bool ledState = false;

// Send status
bool lastSendSuccess = false;

// Function declarations
void setupPins();
void setupEspNow();
void readSensors();
void sendDataToHost();
void onEspNowSend(const uint8_t *mac_addr, esp_now_send_status_t status);
void onEspNowReceive(const esp_now_recv_info_t *info, const uint8_t *data, int len);

void setup() {
    Serial.begin(SERIAL_BAUD_RATE);

    // Setup pins
    setupPins();

    // Setup ESP-NOW
    setupEspNow();

    // Initial reading
    readSensors();

    Serial.println("{\"status\":\"ready\",\"device\":\"fes-slug\",\"id\":" + String(SLUG_ID) + "}");
}

void loop() {
    unsigned long currentTime = millis();

    // Read sensors periodically
    if (currentTime - lastSensorRead >= SENSOR_READ_INTERVAL_MS) {
        readSensors();
        lastSensorRead = currentTime;
    }

    // Send data via ESP-NOW
    if (currentTime - lastEspNowSend >= ESPNOW_SEND_INTERVAL_MS) {
        sendDataToHost();
        lastEspNowSend = currentTime;
    }

    // Blink LED (faster if connected, slower if not)
    unsigned long blinkInterval = lastSendSuccess ? LED_BLINK_INTERVAL_MS : LED_BLINK_INTERVAL_MS * 2;
    if (currentTime - lastLedBlink >= blinkInterval) {
        ledState = !ledState;
        digitalWrite(PIN_LED, ledState);
        lastLedBlink = currentTime;
    }
}

void setupPins() {
    // LED output
    pinMode(PIN_LED, OUTPUT);
    digitalWrite(PIN_LED, LOW);

    // Digital inputs with pull-up
    for (int i = 0; i < NUM_DIGITAL_INPUTS; i++) {
        pinMode(digitalPins[i], INPUT_PULLUP);
    }

    // Set ADC attenuation for full 3.3V range
    analogSetAttenuation(ADC_11db);
}

void setupEspNow() {
    // Initialize WiFi in station mode
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();

    // Print MAC address for debugging
    Serial.print("MAC Address: ");
    Serial.println(WiFi.macAddress());

    // Initialize ESP-NOW
    if (esp_now_init() != ESP_OK) {
        Serial.println("{\"error\":\"ESP-NOW init failed\"}");
        return;
    }

    // Register callbacks
    esp_now_register_send_cb(onEspNowSend);
    esp_now_register_recv_cb(onEspNowReceive);

    // Register broadcast peer (will be replaced when host responds)
    memcpy(peerInfo.peer_addr, hostMacAddress, 6);
    peerInfo.channel = ESPNOW_CHANNEL;
    peerInfo.encrypt = false;

    if (esp_now_add_peer(&peerInfo) != ESP_OK) {
        Serial.println("{\"error\":\"Failed to add peer\"}");
    }
}

void readSensors() {
    // Read ADC channels
    for (int i = 0; i < NUM_ADC_CHANNELS; i++) {
        int rawValue = analogRead(adcPins[i]);
        adcValues[i] = (rawValue * ADC_VREF) / ADC_MAX;
    }

    // Read digital inputs (inverted - pull-up means LOW = active)
    for (int i = 0; i < NUM_DIGITAL_INPUTS; i++) {
        digitalValues[i] = (digitalRead(digitalPins[i]) == LOW);
    }
}

void sendDataToHost() {
    JsonDocument doc;

    doc["slug_id"] = SLUG_ID;
    doc["timestamp"] = millis();

    JsonArray sensors = doc["sensors"].to<JsonArray>();
    for (int i = 0; i < NUM_ADC_CHANNELS; i++) {
        sensors.add(round(adcValues[i] * 1000) / 1000.0);
    }

    JsonArray digitals = doc["digitals"].to<JsonArray>();
    for (int i = 0; i < NUM_DIGITAL_INPUTS; i++) {
        digitals.add(digitalValues[i]);
    }

    // Serialize to buffer
    char buffer[JSON_BUFFER_SIZE];
    size_t len = serializeJson(doc, buffer, JSON_BUFFER_SIZE);

    // Send via ESP-NOW
    esp_err_t result = esp_now_send(hostMacAddress, (uint8_t*)buffer, len);

    if (result != ESP_OK) {
        Serial.println("{\"error\":\"ESP-NOW send failed\"}");
    }
}

// ESP-NOW send callback
void onEspNowSend(const uint8_t *mac_addr, esp_now_send_status_t status) {
    lastSendSuccess = (status == ESP_NOW_SEND_SUCCESS);

    if (!lastSendSuccess) {
        Serial.println("{\"warning\":\"ESP-NOW delivery failed\"}");
    }
}

// ESP-NOW receive callback (for host discovery/commands)
void onEspNowReceive(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
    // If we receive from a host, register it as our peer
    if (!hostRegistered) {
        // Remove broadcast peer
        esp_now_del_peer(hostMacAddress);

        // Add specific host peer
        memcpy(hostMacAddress, info->src_addr, 6);
        memcpy(peerInfo.peer_addr, hostMacAddress, 6);

        if (esp_now_add_peer(&peerInfo) == ESP_OK) {
            hostRegistered = true;
            Serial.println("{\"status\":\"host registered\"}");
        }
    }

    // Parse any commands from host
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, data, len);

    if (!error) {
        const char* cmd = doc["cmd"];
        if (cmd && strcmp(cmd, "identify") == 0) {
            // Flash LED rapidly for identification
            for (int i = 0; i < 10; i++) {
                digitalWrite(PIN_LED, HIGH);
                delay(100);
                digitalWrite(PIN_LED, LOW);
                delay(100);
            }
        }
    }
}
