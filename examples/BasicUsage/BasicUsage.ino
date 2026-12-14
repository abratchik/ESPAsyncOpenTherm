#include <Arduino.h>
#include <ESPAsyncOpenTherm.h>

constexpr uint8_t OT_RX_PIN = 5;
constexpr uint8_t OT_TX_PIN = 4;
AsyncOpenTherm openTherm;

void onOpenThermResponse(OpenThermMessageID id,
                         AsyncOpenTherm::MessageType type,
                         AsyncOpenTherm::State status,
                         uint16_t data) {
  Serial.print("Transaction status: ");
  switch (status) {
    case AsyncOpenTherm::State::DONE:
      Serial.println("DONE");
      break;
    case AsyncOpenTherm::State::TIMEOUT:
      Serial.println("TIMEOUT");
      break;
    case AsyncOpenTherm::State::ERROR:
      Serial.println("ERROR");
      break;
    default:
      break;
  }

  if (type != AsyncOpenTherm::MessageType::NO_RESPONSE) {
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

  // Both pins connect to a logic-level OpenTherm interface, never directly
  // to the OpenTherm bus.
  if (!openTherm.init(OT_RX_PIN, OT_TX_PIN)) {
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
