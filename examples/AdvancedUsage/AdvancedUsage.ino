/**
 * This sketch illustrates andvanced usage of ESPAsyncOpenTherm lib.
 * 
 * Please build  this example with DEBUG_ESP_ASYNC_OPENTHERM_DISCOVERY flag enabled
 * and DEBUG_ESP_PORT=Serial (see platformio.ini)
 */

#include <Arduino.h>
#include <OTApplication.h>
#include <OTDiscovery.h>
#include <OTScheduler.h>

constexpr uint8_t OT_RX_PIN = 5;
constexpr uint8_t OT_TX_PIN = 4;
// Confirmed for the direct GPIO-to-GPIO simulator setup. Set this according
// to the logic polarity expected at a real adapter's TX/RX.
constexpr bool OT_RX_INVERTED = true;
constexpr bool OT_TX_INVERTED = true;

OTApplication otApp;
OTDiscovery otDisco;
OTScheduler otScheduler;

uint8_t previousSlaveStatus = 0;
bool hasPreviousSlaveStatus = false;
bool statusPrintPending = false;
OpenThermMessageID pendingSensorID;
uint16_t pendingSensorValue = 0;
bool sensorPrintPending = false;
OTEntryType sensorValueType = OTEntryType::U16;

void onSlaveResponse(bool success, OpenThermMessageID id, uint16_t data,
                     AsyncOpenTherm::OTState status) {
    if (!success || status != AsyncOpenTherm::OTState::DONE) {
        return;
    }

    if (id == OpenThermMessageID::Status) {
        const uint8_t slaveStatus = static_cast<uint8_t>(data);
        if (!hasPreviousSlaveStatus || slaveStatus != previousSlaveStatus) {
            previousSlaveStatus = slaveStatus;
            hasPreviousSlaveStatus = true;
            statusPrintPending = true;
        }
        return;
    }

    OTMessage message;
    if (getMessageIDIndex(id, &message) < OT_MESSAGES_SIZE &&
        message.funcgrp == OTF_SENSORS) {
        pendingSensorID = id;
        sensorValueType = message.type; 
        pendingSensorValue = data;
        sensorPrintPending = true;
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
    otScheduler.begin(&otDisco);
    if (!otScheduler.scheduleFuncGroup(OTF_SENSORS, 30,
                                       OTScheduleUnit::SECONDS)) {
        Serial.println("Failed to schedule sensor refresh.");
    }
}

void loop() {
    otApp.run();
    otDisco.run();
    if( otDisco.status() == OTDS_DONE) {
        otScheduler.run();
    }

    if (statusPrintPending) {
        Serial.print("Slave status changed: 0x");
        Serial.println(previousSlaveStatus, BIN);
        statusPrintPending = false;
    }

    if (otDisco.status() == OTDS_DONE && sensorPrintPending) {
        Serial.print("Sensor ID ");
        Serial.print(static_cast<uint8_t>(pendingSensorID));
        Serial.print(" value: ");
        switch(sensorValueType) {
            case OTEntryType::FLOAT8_8:
                Serial.printf("%.02f\n", OTProtocol::fromF8_8(pendingSensorValue));
                break;
            case OTEntryType::FLAG8_8:
                Serial.println(pendingSensorValue, BIN);
                break;
            case OTEntryType::FLAG8_U8:
                Serial.print( static_cast<uint8_t>((pendingSensorValue & 0xFF00) >> 8), BIN);
                Serial.print(" | ");
                Serial.println( static_cast<uint8_t>(pendingSensorValue & 0x00FF), HEX);
                break;
            default:
                Serial.println(pendingSensorValue, HEX);
                break;
        }
        
        sensorPrintPending = false;
    }
}
