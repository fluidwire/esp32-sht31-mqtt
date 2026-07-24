/*
 * ESP32 SHT31 Temp/Humidity MQTT Publisher
 * -----------------------------------------
 * Reads a Sensirion SHT31 (temperature + relative humidity) over I2C and
 * publishes both to an MQTT broker as a compact JSON payload every 30
 * seconds.
 *
 * The SHT31 is a more accurate, better-calibrated I2C alternative to the
 * DHT22 used in the flagship esp32-mqtt-publisher sample. It is a drop-in
 * upgrade path for environmental nodes. This sketch also shows the SHT31's
 * built-in heater command, which briefly warms the sensor to shed
 * condensation in humid / outdoor deployments.
 *
 * Required libraries (install via Library Manager):
 *   - "PubSubClient" by Nick O'Leary
 *   - "Adafruit SHT31 Library" by Adafruit
 *   - "Adafruit BusIO" by Adafruit (dependency)
 *
 * Wiring (I2C):
 *   SHT31 VIN -> ESP32 3V3
 *   SHT31 GND -> ESP32 GND
 *   SHT31 SCL -> ESP32 GPIO22 (SCL)
 *   SHT31 SDA -> ESP32 GPIO21 (SDA)
 *
 *   Default I2C address is 0x44 (ADDR pin low). Tie ADDR high for 0x45.
 *
 * Setup:
 *   1. Copy config.h.example to config.h
 *   2. Fill in WiFi + MQTT broker details.
 *   3. Flash. Open Serial Monitor at 115200.
 *
 * Sample MQTT payload:
 *   {"temp_c":24.53,"hum_pct":58.21,"uptime_s":120}
 *
 * (c) 2026 Fluidwire. Released under the MIT License.
 * https://github.com/fluidwire
 */

#include <WiFi.h>
#include <Wire.h>
#include <PubSubClient.h>
#include <Adafruit_SHT31.h>
#include "config.h"

const uint32_t PUBLISH_INTERVAL_MS = 30 * 1000UL;

// Run the on-chip heater for a few seconds every this-many publishes to
// clear condensation. Set to 0 to disable. 120 publishes * 30 s = ~1 hour.
const uint32_t HEATER_EVERY_N_PUBLISH = 120;

WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);
Adafruit_SHT31 sht31;

bool haveSHT = false;

void connectWiFi() {
  Serial.print(F("[wifi] connecting to "));
  Serial.println(WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print('.');
  }
  Serial.println();
  Serial.print(F("[wifi] IP: "));
  Serial.println(WiFi.localIP());
}

void connectMQTT() {
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  while (!mqtt.connected()) {
    Serial.print(F("[mqtt] connecting... "));
    bool ok = strlen(MQTT_USER) > 0
      ? mqtt.connect(MQTT_CLIENT_ID, MQTT_USER, MQTT_PASSWORD)
      : mqtt.connect(MQTT_CLIENT_ID);
    if (ok) {
      Serial.println(F("ok"));
    } else {
      Serial.print(F("failed state="));
      Serial.println(mqtt.state());
      delay(2000);
    }
  }
}

// Briefly pulse the SHT31 heater to drive off condensation, then turn it
// back off. The heater warms the element ~3-5 degC, so readings are wrong
// while it runs -- we skip publishing during the pulse.
void runHeaterPulse() {
  Serial.println(F("[sht31] heater pulse (5 s)"));
  sht31.heater(true);
  delay(5000);
  sht31.heater(false);
}

void setup() {
  Serial.begin(115200);
  delay(200);

  Wire.begin();

  // Default address 0x44; tie ADDR high and use 0x45 if needed.
  haveSHT = sht31.begin(0x44);
  if (haveSHT) {
    Serial.println(F("[sht31] found"));
  } else {
    Serial.println(F("[sht31] NOT FOUND -- check wiring / address"));
  }

  connectWiFi();
}

void loop() {
  static uint32_t lastPublish = 0;
  static uint32_t publishCount = 0;

  if (!mqtt.connected()) connectMQTT();
  mqtt.loop();

  uint32_t now = millis();
  if (now - lastPublish >= PUBLISH_INTERVAL_MS || lastPublish == 0) {
    float t = NAN;
    float h = NAN;
    if (haveSHT) {
      t = sht31.readTemperature();
      h = sht31.readHumidity();
    }

    char buf[96];
    if (!isnan(t) && !isnan(h)) {
      snprintf(buf, sizeof(buf),
               "{\"temp_c\":%.2f,\"hum_pct\":%.2f,\"uptime_s\":%lu}",
               t, h, (unsigned long)(now / 1000UL));
    } else {
      // Sensor missing or read failed -- still emit a heartbeat.
      snprintf(buf, sizeof(buf),
               "{\"error\":\"sht31_read_failed\",\"uptime_s\":%lu}",
               (unsigned long)(now / 1000UL));
    }

    Serial.print(F("[mqtt] "));
    Serial.println(buf);
    mqtt.publish(MQTT_TOPIC, buf);

    lastPublish = now;
    publishCount++;

    if (haveSHT && HEATER_EVERY_N_PUBLISH > 0 &&
        (publishCount % HEATER_EVERY_N_PUBLISH) == 0) {
      runHeaterPulse();
    }
  }

  delay(50);
}
