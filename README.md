# ESPAsyncOpenTherm

**ESPAsyncOpenTherm** is a lightweight OpenTherm communication library for
ESP-based Arduino projects. Its goal is to communicate with OpenTherm devices
such as boilers without blocking the main loop.

> **Development status:** basic ESP8266 TX/RX and request/response handling are
> implemented. Test on a hardware interface and boiler before relying on this
> library in an installation.

## Implemented

- A GPIO change interrupt timestamps RX edges into a fixed-size queue.
- `run()` decodes queued edges outside interrupt context and validates frame
  parity.
- ESP8266 hardware timer 1 schedules TX Manchester half-bit transitions at
  500 µs in auto-reload mode, avoiding per-interrupt timer rearm drift.
- Master requests are built with even parity; responses must match the request
  data ID and expected response type.
- `readReceivedFrame()` retrieves valid frames and `takeTransactionResult()`
  reports a completed response or timeout.
- `send(request, callback)` optionally reports transaction completion with
  the response frame and `DONE`, `TIMEOUT`, or `ERROR` status.
- Diagnostic output is emitted by the library through
  `DEBUG_ASYNC_OPENTHERM`; enable it with `DEBUG_ESP_ASYNC_OPENTHERM` and set
  `DEBUG_ESP_PORT` to the desired Arduino serial port.
- `takeRxOverflow()` reports and clears an edge-queue overflow; the
  `invalidFrameCount()` counter reports frames rejected by parity validation.

The decoder assumes 1 ms OpenTherm bits (500 µs half-bits), MSB-first framing,
and even parity. TX Manchester encoding sends logical `1` as LOW→HIGH and
logical `0` as HIGH→LOW, with HIGH as the idle level. `init(rxPin, txPin,
rxInverted, txInverted)` allows signal polarity to be configured independently.
These options describe polarity at the ESP GPIO pins; an interface adapter may
invert the signal, so select them for the adapter's logic-level input/output.
`readReceivedFrame(frame)` returns each decoded frame once; if multiple valid
frames arrive before the application reads them, the most recent frame is
returned.

```cpp
AsyncOpenTherm openTherm;

void onResponse(OpenThermMessageID id, AsyncOpenTherm::MessageType type, 
                AsyncOpenTherm::State status,
                uint16_t data ) {
  // Called from run(), outside interrupt context.
}

void setup() {
  openTherm.init(5, 4); // RX/TX connect to an OpenTherm interface circuit
  const uint32_t request = AsyncOpenTherm::makeMessage(
      AsyncOpenTherm::MessageType::READ_DATA, OpenThermMessageID::Status, 0);
  openTherm.send(request, onResponse); // callback is optional
}

void loop() {
  openTherm.run();
}
```

The callback runs once from `run()` after a transaction completes. A response
frame triggers it only when the response data ID matches the request. A
matching READ_ACK/WRITE_ACK reports `DONE`; a matching DATA_INVALID,
UNKNOWN_DATA_ID, or unexpected response type reports `ERROR`, with the decoded
response ID, type, and data passed to the callback. A timeout reports
`TIMEOUT`; RX overflow during a transaction reports `ERROR`. For either case
with no response frame, the callback receives the request ID, type
`MessageType::NO_RESPONSE`, and data `0`. Frames with a different ID and frames
with invalid parity do not trigger the callback. Rejected `send()` calls do
not invoke it.

## Hardware and limitations

- Use a suitable OpenTherm interface circuit; do not connect the bus directly
  to ESP pins.
- On ESP8266, this implementation reserves hardware timer 1 while the
  transaction is sending. Do not use another timer-1 feature (such as PWM or
  another timer library) concurrently.
- ESP32 builds use `Ticker` for TX scheduling; that path has not been validated
  on hardware and may have more timing jitter than the ESP8266 timer path.
- The response window is 800 ms. Requests must be READ_DATA or WRITE_DATA
  messages with valid even parity. Responses with other data IDs are ignored;
  a response with the matching ID but an incompatible type completes with
  `ERROR`.

## Compatibility

The current build is configured for Arduino on ESP8266 `esp12e`. ESP32 support
is present but has not yet been validated.

Only one `AsyncOpenTherm` instance can be active at a time. RX and TX must
connect to the logic-level side of an OpenTherm interface circuit. Call
`init()` while the bus is idle so the first captured edge can establish the
frame boundary.

## Installation

The library has not yet been published to the PlatformIO Registry. To use it
from a local checkout, copy this repository into your project's `lib`
directory, or add this repository as a Git dependency once it is published.

## Example

Open `examples/BasicUsage/BasicUsage.ino` for a request/response example.
Change `OT_RX_PIN` and `OT_TX_PIN` to match your interface wiring. The example
uses the serial port for the library's debug output.

Build the example from the repository root with PlatformIO:

```sh
pio run
```

`platformio.ini` enables library diagnostics with
`DEBUG_ESP_ASYNC_OPENTHERM` and routes them to `Serial` using `DEBUG_ESP_PORT`.
Remove those build flags to silence the library diagnostics.

## Project layout

```text
ESPAsyncOpenTherm/
├── examples/
│   └── BasicUsage/
│       └── BasicUsage.ino
├── src/
│   ├── ESPAsyncOpenTherm.cpp
│   ├── ESPAsyncOpenTherm.h
│   └── OTManchesterDecoder.h
├── library.json
├── keywords.txt
├── LICENSE
├── README.md
└── platformio.ini
```

## License

This project is distributed under the MIT License. See [LICENSE](LICENSE).

## Author

Alex Bratchik — [abratchik@gmail.com](mailto:abratchik@gmail.com)
