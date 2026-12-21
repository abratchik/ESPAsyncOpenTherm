/**
 * This sketch illustrates the basic usage of the ESPAsyncOpenTherm library. 
 * The OT Status command (ID=0) is triggered when user is pushing a button, which
 * connects the REQUEST_BUTTON_PIN to the ground. The request and the results are printed 
 * to the Serial output. 
 * 
 * The IN and OUT pins for OT TX/RX lines are configured in OT_RX_PIN and OT_TX_PIN constants.
 * Depending on your setup you may have to update the OT_RX_INVERTED/OT_TX_INVERTED parameters.
 */

#include <Arduino.h>
#include <ESPAsyncOpenTherm.h>

constexpr uint8_t OT_RX_PIN = 5;
constexpr uint8_t OT_TX_PIN = 4;
// Confirmed for the direct GPIO-to-GPIO simulator setup. Set this according
// to the logic polarity expected at a real adapter's TX/RX.
constexpr bool OT_RX_INVERTED = true;
constexpr bool OT_TX_INVERTED = true;

constexpr uint8_t REQUEST_BUTTON_PIN = 14;  // D5 on a D1 mini; connect button to GND.
constexpr uint32_t BUTTON_DEBOUNCE_MS = 30;

AsyncOpenTherm openTherm;
bool lastButtonReading = HIGH;
bool stableButtonState = HIGH;
uint32_t buttonStateChangedAt = 0;

void onOpenThermResponse(OpenThermMessageID id,
                         OTMessageType type,
                         AsyncOpenTherm::OTState status,
                         uint16_t data) {
  Serial.print("Transaction status: ");
  switch (status) {
    case AsyncOpenTherm::OTState::DONE:
      Serial.println("DONE");
      break;
    case AsyncOpenTherm::OTState::TIMEOUT:
      Serial.println("TIMEOUT");
      break;
    case AsyncOpenTherm::OTState::ERROR:
      Serial.println("ERROR");
      break;
    default:
      break;
  }

  if (type != OTMessageType::NO_RESPONSE) {
    Serial.print("Response ID: ");
    Serial.print(static_cast<uint8_t>(id));
    Serial.print(", type: ");
    Serial.print(static_cast<uint8_t>(type));
    Serial.print(", data: 0x");
    Serial.println(data, HEX);
  }
}

void setup() {
  Serial.begin(9600);
  pinMode(REQUEST_BUTTON_PIN, INPUT_PULLUP);
  lastButtonReading = digitalRead(REQUEST_BUTTON_PIN);
  stableButtonState = lastButtonReading;

  // Connect to logic-level signals. Never connect ESP pins directly to the
  // OpenTherm bus; set inversion for the polarity at the adapter interface.
  if (!openTherm.init(OT_RX_PIN, OT_TX_PIN,
                      OT_RX_INVERTED, OT_TX_INVERTED)) {
    Serial.println("Failed to initialize the OpenTherm interface pins.");
    return;
  }
}

void loop() {
  openTherm.run();

  const bool buttonReading = digitalRead(REQUEST_BUTTON_PIN);
  if (buttonReading != lastButtonReading) {
    lastButtonReading = buttonReading;
    buttonStateChangedAt = millis();
  }

  if (buttonReading != stableButtonState &&
      millis() - buttonStateChangedAt >= BUTTON_DEBOUNCE_MS) {
    stableButtonState = buttonReading;
    if (stableButtonState == LOW &&
        !openTherm.send(OTMessageType::READ_DATA,
                        OpenThermMessageID::Status, 0,
                        onOpenThermResponse)) {
      Serial.println("Failed to send the OpenTherm request.");
    }
  }

  uint32_t frame;
  if (openTherm.readReceivedFrame(frame)) {
    Serial.print("Received frame: 0x");
    Serial.println(frame, HEX);
  }
}
