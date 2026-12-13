#include <Arduino.h>
#include <ESPAsyncOpenTherm.h>

constexpr uint8_t OT_RX_PIN = 5;
constexpr uint8_t OT_TX_PIN = 4;
AsyncOpenTherm openTherm;

void onOpenThermResponse(uint32_t response, AsyncOpenTherm::State status) {
  Serial.print("Transaction status: ");
  switch (status) {
    case AsyncOpenTherm::State::DONE:
      Serial.println("DONE");
      Serial.print("Response: 0x");
      Serial.println(response, HEX);
      break;
    case AsyncOpenTherm::State::TIMEOUT:
      Serial.println("TIMEOUT");
      break;
    case AsyncOpenTherm::State::ERROR:
      Serial.println("ERROR");
      Serial.print("Error response: 0x");
      Serial.println(response, HEX);
      break;
    default:
      break;
  }
}

void setup() {
  Serial.begin(9600);

  // Both pins connect to a logic-level OpenTherm interface, never directly
  // to the OpenTherm bus.
  if (!openTherm.begin(OT_RX_PIN, OT_TX_PIN)) {
    Serial.println("Failed to initialize the OpenTherm interface pins.");
    return;
  }

  const uint32_t request = AsyncOpenTherm::makeMessage(
      AsyncOpenTherm::MessageType::READ_DATA, OpenThermMessageID::Status, 0);
  if (!openTherm.send(request, onOpenThermResponse)) {
    Serial.println("Failed to send the OpenTherm request.");
  }
}

void loop() {
  openTherm.run();

  uint32_t frame;
  if (openTherm.readReceivedFrame(frame)) {
    Serial.print("Received frame: 0x");
    Serial.println(frame, HEX);
  }
}
