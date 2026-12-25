/**
 * This sketch illustrates andvanced usage of ESPAsyncOpenTherm lib.
 * 
 * Please build  this example with DEBUG_ESP_ASYNC_OPENTHERM_DISCOVERY flag enabled
 * and DEBUG_ESP_PORT=Serial (see platformio.ini)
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

uint8_t previousSlaveStatus = 0;
bool hasPreviousSlaveStatus = false;
bool statusPrintPending = false;

void onSlaveResponse(bool success, OpenThermMessageID id, uint16_t data,
                     AsyncOpenTherm::OTState status) {
    if (!success || status != AsyncOpenTherm::OTState::DONE ||
        id != OpenThermMessageID::Status) {
        return;
    }

    const uint8_t slaveStatus = static_cast<uint8_t>(data);
    if (!hasPreviousSlaveStatus || slaveStatus != previousSlaveStatus) {
        previousSlaveStatus = slaveStatus;
        hasPreviousSlaveStatus = true;
        statusPrintPending = true;
    }
}

void setup() {
    Serial.begin(9600);

    if (!otApp.begin(OT_RX_PIN, OT_TX_PIN, OT_RX_INVERTED, OT_TX_INVERTED,
                     onSlaveResponse)) {
        Serial.println("Failed to initialize OpenTherm application.");
        return;
    }

    // start discovery
    otDisco.begin(&otApp);
}

void loop() {
    otApp.run();
    otDisco.run();

    if (statusPrintPending) {
        Serial.print("Slave status changed: 0x");
        Serial.println(previousSlaveStatus, HEX);
        statusPrintPending = false;
    }
}
