# Release steps
- Update VERSION in firmware/firmware.ino.
- Ensure the firmware builds in GitHub Actions.
- Push a version tag such as v1.0.1 to trigger a release.
- GitHub Actions attaches the compiled firmware binary.
- Devices poll for releases every six hours after updater support is installed.

Do not use a release until checkForUpdate() implements secure HTTPS, release-version
comparison, and binary download. Existing ArduinoOTA and /update upload remain the recovery paths.
