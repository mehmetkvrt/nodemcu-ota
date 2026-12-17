# NodeMCU DHT22 OTA

ESP8266 NodeMCU firmware with DHT22 readings, existing browser-based OTA upload, ArduinoOTA, and GitHub Release based automatic updates.

## Important setup

Automatic update code must first be installed onto the device using the existing `/update` page or Arduino IDE. The device checks GitHub Releases every 6 hours. When a newer release is published, it downloads `firmware.bin` and installs it. The existing ArduinoOTA and browser updater remain enabled.

## Publish a firmware version

1. Update `VERSION` in `firmware/firmware.ino`.
2. Commit and push changes to `main`.
3. Create and push a tag matching the version, for example `v1.0.1`.
4. GitHub Actions builds the firmware and attaches `firmware.bin` to a GitHub Release.

## Hardware

- DHT22 VDD → 3V3
- DHT22 DATA → D2
- DHT22 GND → G

The project preserves the original web dashboard and upload route.

## Security note

Before publishing this repository, change the OTA and web-update passwords in the sketch. Do not use the example passwords on a network you do not trust.
