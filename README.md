# esp32-sht31-mqtt — publish SHT31 temperature and humidity over MQTT

IoT example by [Fluidwire](https://fluidwire.com/).

Sample sketch for an ESP32 dev board that reads a **Sensirion SHT31** (temperature + relative humidity) over I2C and publishes both to an MQTT broker as a compact JSON message every 30 seconds.

The SHT31 is a more accurate, factory-calibrated I2C alternative to the DHT22 in the flagship [esp32-mqtt-publisher](https://github.com/fluidwire/esp32-mqtt-publisher) sample — a drop-in upgrade path for environmental nodes. This sketch also demonstrates the SHT31's built-in **heater command**, which briefly warms the element to shed condensation in humid or outdoor deployments.

## What it does

Every 30 seconds it reads temperature and humidity from the SHT31 and publishes a single JSON payload to one MQTT topic. Roughly once an hour it pulses the on-chip heater for 5 seconds to drive off condensation (skipping the publish during the pulse, since the heater warms the reading).

## Required hardware

- 1x ESP32 dev board
- 1x SHT31 breakout (e.g. Adafruit SHT31-D, or a generic GY-SHT31 module)
- An MQTT broker (local Mosquitto, or a public test broker like `broker.hivemq.com`)
- A 2.4 GHz WiFi network

## Required libraries

Install via Library Manager:

- **PubSubClient** by Nick O'Leary
- **Adafruit SHT31 Library** by Adafruit
- **Adafruit BusIO** by Adafruit (dependency)

## Wiring (I2C)

| SHT31 pin | ESP32 pin |
|-----------|-----------|
| VIN       | 3V3       |
| GND       | GND       |
| SCL       | GPIO22    |
| SDA       | GPIO21    |

Default I2C address is **0x44** (ADDR pin low). Tie ADDR high for **0x45** and change `sht31.begin(0x44)` to match.

## Setup

1. Copy `config.h.example` → `config.h`. Fill in your WiFi + MQTT broker details.
2. Wire the SHT31 to the I2C pins above.
3. Flash. Open the Serial Monitor at **115200 baud**.

## Expected serial output

```
[sht31] found
[wifi] connecting to my-network
....
[wifi] IP: 192.168.1.42
[mqtt] connecting... ok
[mqtt] {"temp_c":24.53,"hum_pct":58.21,"uptime_s":0}
[mqtt] {"temp_c":24.55,"hum_pct":58.18,"uptime_s":30}
```

Subscribe from your machine to watch the data arrive:

```
mosquitto_sub -h broker.hivemq.com -t fluidwire/demo/sht31
```

## Troubleshooting

- **`[sht31] NOT FOUND`** — check the SDA/SCL wiring and the I2C address. Most generic modules are 0x44; a few break out ADDR high at 0x45.
- **`failed state=-2`** on MQTT — the broker host/port is wrong or unreachable. `-2` is a network/connection failure.
- **Readings drift high in humid conditions** — that's exactly what the heater pulse is for. Lower `HEATER_EVERY_N_PUBLISH` to run it more often.

## Security note

This sketch keeps your WiFi and MQTT credentials in `config.h`, which is `.gitignore`'d — it never gets committed. Only `config.h.example` ships in the repo. Never hardcode real SSID/password into the `.ino`. For a public broker, anyone subscribed to your topic can see the data; use a private broker with `MQTT_USER`/`MQTT_PASSWORD` (and TLS — see [esp32-mqtt-tls-secure](https://github.com/fluidwire/esp32-mqtt-tls-secure)) for anything sensitive.

## License

MIT — see [LICENSE](LICENSE).

## Got stuck?

Drop by [fluidwire.com](https://fluidwire.com/) — happy to help.
