# ESPAsyncOpenTherm

**ESPAsyncOpenTherm** is a lightweight OpenTherm communication library for
ESP-based Arduino projects. Its goal is to communicate with OpenTherm devices
such as boilers without blocking the main loop.

> **Development status:** the low-level asynchronous transport,
> queue-based `OTApplication`, `OTDiscovery` and `OTScheduler`APIs are implemented.
> Hardware behavior should be validated with the intended OpenTherm interface and
> boiler before using this library in an installation. 
> ESP32 support is present but has not yet been validated on hardware.

## Library structure

The library is organized in three layers. Use the layer that best fits your
application:

1. **`AsyncOpenTherm`** (`ESPAsyncOpenTherm.h`) is the low-level API. It sends
   and receives individual OpenTherm frames asynchronously, so an application
   can issue a read or write request and handle its result from a callback
   without blocking the main loop.
2. **`OTApplication`** (`OTApplication.h`) builds on that transport with a
   command queue. It schedules commands by priority, tracks which message IDs
   the slave supports, and periodically sends a status heartbeat. An optional
   `OTDoneCallback` passed to `begin()` is called for every successful slave
   response. Call `OTApplication::run()` regularly from `loop()` to process the
   transport and advance queued commands. Call `OTDiscovery::run()` regularly
   as well to start its one-time configuration scan after the application-group
   probes complete.
3. **`OTDiscovery`** (`OTDiscovery.h`) and **`OTScheduler`** (`OTScheduler.h`) 
   are the high-level API. 
   **`OTDiscovery`** uses `OTApplication` and its queue to probe the slave's 
   functional groups, discover readable configuration parameters, and provide 
   access to reads and writes of OpenTherm paramters. Use `getParam()` to 
   retrieve a discovered or locally submitted value, and `setParam()` to submit
   a writable configuration value.
   `OTDiscovery` does not communicate with the OT bus independently: it reuses
   `OTApplication`'s queue to retreive OT param values and store it in the internal
   cache.
   **`OTScheduler`** allows to schedule periodic updates of OT param values cached
   in the OTDiscovery instance. This allows to read those params, which require 
   frequent polling - like sensor values, for example. 

## Implemented

- **Non-blocking frame transport:** RX edges are captured by a GPIO interrupt
  into a fixed-size queue. `run()` decodes queued edges outside interrupt
  context, validates frame parity, and advances asynchronous transactions.
- **OpenTherm requests and responses:** master frames are built with even
  parity. A callback passed to `send()` receives the completed transaction
  result (`DONE`, `TIMEOUT`, or `ERROR`), along with response details when a
  matching response is received.
- **Queue-based application support:** `OTApplication` schedules commands by
  priority, tracks the support status of message IDs, and generates a status
  heartbeat to monitor the slave connection.
- **Slave discovery and configuration:** `OTDiscovery` determines supported
  application groups, reads supported RO/RW configuration parameters, and
  provides `getConfigParam()` and `setConfigParam()` accessors.
- **Periodic updates of parameters and functional groups:** `OTSchedule` 
  allows to configure periodic updates for individual params as well as 
  functional groups of params. 

The decoder assumes 1 ms OpenTherm bits (500 µs half-bits), MSB-first framing,
and even parity. TX Manchester encoding sends logical `1` as LOW→HIGH and
logical `0` as HIGH→LOW, with HIGH as the idle level. `init(rxPin, txPin,
rxInverted, txInverted)` allows signal polarity to be configured independently.
These options describe polarity at the ESP GPIO pins; an interface adapter may
invert the signal, so select them for the adapter's logic-level input/output.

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

## Installation

The library has not yet been published to the PlatformIO Registry. To use it
from a local checkout, copy this repository into your project's `lib`
directory, or add this repository as a Git dependency once it is published.

## Examples

The repository includes two sketches, demonstrating the low- and high-level
APIs:

- [`BasicUsage.ino`](examples/BasicUsage/BasicUsage.ino) shows direct,
  low-level use of `AsyncOpenTherm`: it submits a status read when a button is
  pressed, handles the asynchronous response, and prints received frames.
- [`AdvancedUsage.ino`](examples/AdvancedUsage/AdvancedUsage.ino) shows the
  high-level `OTApplication`, `OTDiscovery` and `OTScheduler` APIs, including 
  the application heartbeat, connection status, slave status, discovery and
  scheduled updates.

In high-level applications, `OTDiscovery` discovers readable IDs from
supported application groups and caches their raw payloads. Use
`getParam(id, value)` to retrieve a cached payload and `setParam(id, value)` to
submit a write to a writable ID. To refresh a known-supported value, call
`refreshParam(id)`; use `refreshFuncGroup(group)` to request refreshes for all
readable, supported IDs in a functional group. Refresh requests are dispatched
as queue capacity becomes available, so call `OTDiscovery::run()` regularly.
`OTScheduler` can trigger those refresh methods periodically or once after a
delay. Use `scheduleParam()` / `scheduleFuncGroup()` for periodic refreshes and
`scheduleParamOnce()` / `scheduleFuncGroupOnce()` for one-off refreshes, with
intervals expressed in seconds, hours, days, or fixed 30-day months. Call
`OTScheduler::run()` regularly from `loop()`; it triggers at most one due
schedule entry per call, and waits for discovery to complete before triggering
refreshes. The scheduler has a fixed capacity of 16 entries and returns
`false` if it cannot add a schedule.

Build the example from the repository root with PlatformIO:

```sh
pio run
```

## Project layout

```text
ESPAsyncOpenTherm/
├── examples/
│   ├── AdvancedUsage/
│   │   └── AdvancedUsage.ino
│   └── BasicUsage/
│       └── BasicUsage.ino
├── src/
│   ├── ESPAsyncOpenTherm.cpp / .h
│   ├── OTApplication.cpp / .h
│   ├── OTDiscovery.cpp / .h
│   ├── OTScheduler.cpp / .h
│   ├── OTManchesterDecoder.h
│   └── OTProtocol.h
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
