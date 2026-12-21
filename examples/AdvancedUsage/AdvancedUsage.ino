/**
 * This sketch illustrates andvanced usage of ESPAsyncOpenTherm lib.
 * 
 */

#include <Arduino.h>
#include <OTApplication.h>
#include <OTDiscovery.h>

constexpr uint8_t OT_RX_PIN = 5;
constexpr uint8_t OT_TX_PIN = 4;
// Confirmed for the direct GPIO-to-GPIO simulator setup. Set this according
// to the logic polarity expected at a real adapter's TX/RX.
constexpr bool OT_RX_INVERTED = true;
constexpr bool OT_TX_INVERTED = true;

OTApplication otApp;
OTDiscovery otDisco;

constexpr uint32_t STATUS_CHECK_INTERVAL_MS = 1000;

uint32_t lastStatusCheckAt = 0;
uint8_t previousSlaveStatus = 0;
bool hasPreviousSlaveStatus = false;
bool disconnectedReported = false;

void setup() {
    Serial.begin(9600);

    otApp.begin(OT_RX_PIN, OT_TX_PIN, OT_RX_INVERTED, OT_TX_INVERTED);

    // start discovery
    otDisco.begin(&otApp);
}

void loop() {
    otApp.run();

    const uint32_t now = millis();
    if (static_cast<uint32_t>(now - lastStatusCheckAt) <
        STATUS_CHECK_INTERVAL_MS) {
        return;
    }
    lastStatusCheckAt = now;

    if (!otApp.isConnected()) {
        if (!disconnectedReported) {
            Serial.println("disconnected");
            disconnectedReported = true;
        }
        return;
    }

    disconnectedReported = false;
    const uint8_t slaveStatus = otApp.getSlaveStatus();
    if (!hasPreviousSlaveStatus || slaveStatus != previousSlaveStatus) {
        Serial.print("Slave status: ");
        Serial.println(slaveStatus, HEX);
        previousSlaveStatus = slaveStatus;
        hasPreviousSlaveStatus = true;
    }
}
