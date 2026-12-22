# LED Stairs

Stair lights that follow you. When someone steps onto the stairs at night, the lights
sweep on ahead of them one stair at a time, then switch off behind them.

It runs on a custom ESP32-S3 board with 14 LED outputs and a motion sensor at each end
of the stairs. This is the second version of the project, with a new PCB and new
firmware, and it's in daily use.

## Features

- Lights sweep up or down depending on which end you start from
- Only runs between sunset and sunrise, looked up every day
- Ignores electrical noise, such as a gas hob igniter
- Web page for status, settings and a live log
- Firmware updates over WiFi
- Keeps working through WiFi drops and reboots
- Measures the LED current and estimates power use

## What's in here

| Folder | Contents |
|---|---|
| [`firmware/`](firmware) | ESP32-S3 firmware (PlatformIO, Arduino framework) |
| [`hardware/`](hardware) | PCB design, one folder per board revision |
| [`enclosure/`](enclosure) | 3D printed case |

Changes in each version are in the [changelog](CHANGELOG.md).

## Hardware compatibility

| Board | Firmware |
|---|---|
| v2.0.0 | v2.0.0 and later |

The board revision the firmware is built for is `HARDWARE_VERSION` in
[`build_info.h`](firmware/include/build_info.h).

## Build and flash

You need [PlatformIO](https://platformio.org/install), either the VS Code extension or
the command line.

1. Copy `firmware/include/secrets.example.h` to `firmware/include/secrets.h`, then fill
   in your WiFi details, choose an OTA password and set `SUN_LATITUDE` and
   `SUN_LONGITUDE` to where you live. Git ignores this file.
2. In `firmware/include/network_config.h`, set `TIMEZONE` to match that location.
3. Connect the board over USB and run this from `firmware/`:

   ```
   pio run -e esp32-s3-devkitc-1 -t upload
   ```

After that, updates can go over WiFi:

```
pio run -e esp32-s3-devkitc-1-ota -t upload
```

Built firmware contains your passwords and location, so don't share the `.bin` files.

## Using it

Once the board is on your WiFi, open `http://led-stairs.local` to see its status and
change the settings. The live log is at `http://led-stairs.local/serial`.

## Licence

[CC0 1.0](LICENSE): do what you like with it.
