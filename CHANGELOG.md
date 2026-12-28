# Changelog

Firmware versions, newest first. Each one is a git tag with the same name.

## v2.1.0 (unreleased)

- The web server runs on the second core, so an open web page no longer holds up the
  sensors or lights
- The web page keeps working when a laptop and a phone have it open at the same time, and
  an idle browser no longer blocks the others
- Turned off WiFi power saving, for quicker replies from the board

## v2.0.5 (2026-12-23)

- Releases are now built from `main`; every other build has a suffix in its version
- Moved to PlatformIO platform 9.0.0 (Arduino core 4), with the versions pinned
- New folder structure, README and changelog
- Added the schematic, parts list and Gerbers for the v2.0.0 board
- The location for the sunset lookup is now set in `secrets.h`

Updating to this version over WiFi works as usual. Going back to an older version needs
a USB cable, because the login for WiFi updates has changed.

## v2.0.4 (2026-12-22)

- Added `CLAUDE.md`, a guide to the project and how work on it is done

## v2.0.3 (2026-11-27)

- Added a web page with status and settings
- Added a live log page at `/serial`, with timestamps
- Settings are saved and survive a reboot
- Added an optional fixed IP address
- WiFi connections, drops and reconnects are logged

## v2.0.2 (2026-11-16)

- Sensor noise, such as a gas hob igniter, no longer triggers the lights

## v2.0.1 (2026-10-05)

- Added firmware updates over WiFi
- The night window follows sunset and sunrise, looked up daily
- The firmware version is generated from git

## v2.0.0 (2026-10-02)

- First version for the v2.0.0 board
- Lights sweep up or down from either sensor, and leaving at the far end doesn't start
  a new run
- Startup animation
- WiFi, clock sync and a fixed night window
- LED current measurement
