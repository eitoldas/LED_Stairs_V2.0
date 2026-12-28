# LED Stairs V2.0

Controller for LED-lit stairs. When someone steps onto the stairs at night, the
lights sweep on ahead of them, one stair at a time, then switch off behind them.
It runs on a custom ESP32-S3 board and is installed and in daily use.

## Aims

- Lights that react quickly and reliably to people, and ignore electrical noise.
- Runs unattended: finds the time and sunset itself, survives reboots and WiFi drops.
- Set up and checked from a phone or laptop, without a USB cable.
- A personal project to own and learn from, built one feature at a time. Keep code
  clean, readable and natural rather than production-grade or over-engineered.

## Keeping this file up to date

This file is the starting point for every session, so it must match the code.
**Any change that makes a line here wrong or incomplete updates this file in the
same commit.** That covers features, modules, pins, settings, web endpoints, build
environments, workflow and known limits.

- Before committing or opening a PR, check the diff against this file.
- Describe only what is in the code on this branch. Planned work belongs on Trello.
- Edit or delete outdated lines rather than adding history; git has the history.
- Leave out values that change often (current version, open branches, tuning
  defaults). Say where to find them instead.
- If this file and the code disagree, trust the code and fix this file.

## Planned work: Trello

Board: [LED Stairs](https://trello.com/b/sxTKJm4p/led-stairs) (private; use the
Trello connector). It is the source of truth for what comes next.

- `FIRMWARE Vx.y.z`: one list per firmware version. The lowest open version is the
  current one; its list is archived once released.
- `HARDWARE Vx.y`: changes for the next board revision.
- `FEATURES`, `FUTURE FIRMWARE`: ideas not yet assigned to a version.

Read the card before starting a ticket. Don't build cards that weren't asked for.

### Ticket numbers

Used from `FIRMWARE V2.0.5` and `HARDWARE V2.1` onwards. Cards in `FIRMWARE V2.0.4`
and earlier, and branches made before the numbering, keep their names. Cards in
`FEATURES` and `FUTURE FIRMWARE` have no number; they get one when they move into a
version list.

- Every card title in a version list starts with its number: `FW-<n>: <title>` for firmware and
  `HW-<n>: <title>` for hardware, e.g. `FW-12: Over-current flag`.
- Enclosure work is `HW`. Repo, docs and tooling work is `FW`.
- FW and HW count separately, from 1. The next number is the highest one used on the
  board plus one, **including archived cards and lists**.
- A number is never reused or changed, even if the card moves to another version.
- Branches and PRs carry the same number: branch `feature/FW-12_over_current_flag`,
  PR title `FW-12: Over-current flag`.

### Working on a ticket

- **Create:** search the board for an existing card first. Put the new one in the list
  for its version, or in `FEATURES` / `FUTURE FIRMWARE` if it has none. The description
  says what is wanted and why, what to do, and how to tell it's done.
- **Update:** keep the description matching what is being built. Add the branch name
  when work starts and the PR link once it's open. Work that turns out to be separate
  gets its own card, linked by number.
- **Complete:** once the PR is merged, make the description say what was actually built
  and how it was tested, then mark the card complete. Leave it in its list; the whole
  list is archived at release.

## Features

- **Stair runs:** sensor A starts a run up, sensor B a run down. Runs can overlap.
- **Exit detection:** the far sensor tripping around the end of a sweep is taken as
  the same person leaving, not as someone new.
- **Noise filter:** a sensor must stay high for `SENSOR_CONFIRM_MS` to count, which
  rejects spikes such as a gas hob igniter. A cooldown limits retriggers.
- **Night window:** runs only start between sunset and sunrise, looked up daily from
  api.sunrisesunset.io, or between fixed times. Until the clock is synced, lights
  are always allowed.
- **Startup animation:** plays on boot; sensors are ignored until it finishes.
- **WiFi:** reconnects by itself and logs drops, reasons and downtime. Uses DHCP or
  a fixed IP from the settings.
- **OTA updates:** password-protected uploads over WiFi.
- **Web interface:** `http://led-stairs.local`, or the board's IP address, shows status
  and editable settings, and `/serial` shows the live log. It uses the ESP32's built-in
  server (`esp_http_server`), which keeps several connections open. It runs on the second core, so serving pages doesn't
  hold up the stairs.
- **Saved settings:** timings, night window and network address are kept in flash.
- **Logging:** timestamped lines go to USB serial and a RAM buffer the web page reads.
- **Current sensing:** measures LED current and estimates power.
- **Versioning:** the firmware version is generated from git tags at build time.

## Hardware

- ESP32-S3, 14 MOSFET channels (one per stair), 2 PIR sensors, a CH70120 hall-effect
  current sensor and a 12 V LED supply.
- Pins are in `include/config.h`; the board revision is `HARDWARE_VERSION` in
  `include/build_info.h`.
- Outputs are on/off only. The ESP32-S3 has 8 hardware PWM channels for 14 outputs,
  so dimming would need another approach (software PWM or a PWM chip).
- Analog inputs must be on ADC1 pins, because ADC2 doesn't work while WiFi is active.

## Repo layout

| Path | What it holds |
|---|---|
| `firmware/` | The PlatformIO project |
| `hardware/` | PCB design, one `v<revision>/` folder per board; layout in its README |
| `enclosure/` | 3D printed case; layout in its README |
| `README.md` | For visitors: what it is, how to build it, which firmware fits which board |
| `CHANGELOG.md` | What changed in each firmware version |

A change people would notice gets a line in `CHANGELOG.md` under the unreleased version.
At release, that heading gets the date.

## Code layout

The PlatformIO project (Arduino framework) is in `firmware/`.

| Path | What it does |
|---|---|
| `src/main.cpp` | Creates the main objects, then calls `init()` and `update()` on each |
| `include/` | Compile-time config: `config.h`, `network_config.h`, `animation_config.h`, `build_info.h` |
| `lib/stairs_manager` | Decides what a sensor trigger does; owns the three modules below |
| `lib/sensor_driver` | PIR interrupts, noise filter, cooldown |
| `lib/animation_engine` | On/off schedule per stair, startup animation |
| `lib/led_driver` | Switches the output pins |
| `lib/connection_manager` | WiFi, OTA, daily refresh, night window; owns the three modules below |
| `lib/wifi_driver` | Connection, reconnects, fixed IP |
| `lib/ntp_driver` | Clock sync |
| `lib/sun_times_driver` | Sunrise and sunset lookup |
| `lib/web_interface` | Web server and JSON API, in its own task on core 0; pages in `web_page.h` and `serial_page.h` |
| `lib/settings_store` | Runtime settings in NVS flash (global `Settings`) |
| `lib/logger` | Global `Log` |
| `lib/current_sensor` | Current and power readings |
| `lib/device_info` | Versions, device ID, reset reason |
| `scripts/` | `version.py` (version from git), `ota_auth.py` (OTA password for uploads) |

Web API: `GET /api/status`, `GET` and `POST /api/settings`,
`POST /api/settings/defaults`, `GET /api/logs?since=<total>`.

A new runtime setting touches `StairSettings` and the load, save, defaults and
validation code in `settings_store`, the JSON code in `web_interface.cpp`, and the
form in `web_page.h`.

## Build and flash

Run from `firmware/`. First copy `include/secrets.example.h` to
`include/secrets.h` and fill in the WiFi details, OTA password and location.

| Command | Use |
|---|---|
| `pio run` | Build only |
| `pio run -e esp32-s3-devkitc-1 -t upload` | Flash over USB |
| `pio run -e esp32-s3-devkitc-1-ota -t upload` | Flash over WiFi |
| `pio run -e esp32-s3-devkitc-1-test-ota -t upload` | Flash a test build over WiFi |

- The platform and library versions are pinned in `platformio.ini`. Change them only on
  purpose, in their own ticket, and retest WiFi, OTA and the sensors afterwards.
- The test build ignores the night window so the stairs can be tried in the day.
  Flash the normal build again afterwards.
- There are no automated tests. Check a change by building it, flashing it and
  reading the log at `/serial`.
- Flashing changes the real stairs, so only do it when asked.

## Code conventions

- One class per folder in `lib/`, with an `init()` / `update()` lifecycle.
- Everything except the web server runs in one loop, on core 1. Use `millis()`
  deadlines, never `delay()`.
- The web task on core 0 shares data with the loop. Anything a web handler reads or
  changes needs a `std::mutex` or `std::atomic`; `Log` and `Settings` have their own.
  Only log from those two tasks: `Log` keeps one unfinished line per core.
- A web handler must never wait in a busy loop, or it can trip the core 0 watchdog
  (see `network_config.h`).
- Interrupts and WiFi events only set `volatile` flags; the main loop does the work.
- Allman braces, 4 spaces, `PascalCase` classes, `camelCase` methods, `m_camelCase`
  members, `enum class`.
- `constexpr` constants in `SCREAMING_SNAKE_CASE`, and `#pragma once` in new headers.
- Log through `Log`, not `Serial`.
- Comment only what the code can't say itself, usually the reason behind it.

## Git and releases

- Branch `feature/FW-<n>_<snake_case_name>` (or `HW-<n>`) from `develop`, and open PRs
  into `develop`. See [Ticket numbers](#ticket-numbers).
- Open a PR only when asked. The owner tests on the stairs, merges the PRs and
  pushes the tags.
- To release, date the changelog on a `feature/FW-<n>_release_vX.Y.Z` branch from
  `develop` and merge that into `main` with a PR (a merge commit, not a squash). Put an
  annotated `vX.Y.Z` tag on the merge commit, then build and flash from `main`. Only that
  build gets the plain version; every other build has a suffix, as described at the top
  of `scripts/version.py`.
- Straight after a release, fast-forward `develop` to `main` (`git merge --ff-only main`)
  and push it. Otherwise `develop` builds don't move on to the next version number.
- The repo is public. Never commit or print `include/secrets.h`, and keep passwords,
  the home location and home network details out of code, commits and this file.

## Known limits

- The daily refresh (NTP and sun times) blocks the loop, usually for about a second
  and for longer if a server doesn't answer. Sensors and animations wait meanwhile.
- Saving settings writes to flash, which briefly pauses both cores.
- The web server keeps several connections open but answers one request at a time. A
  browser that stops halfway through a request holds up the others for
  `WEB_STALL_TIMEOUT_S`. The stairs aren't affected.
- `led-stairs.local` doesn't resolve every time on every device. The IP address always
  works.
- After the network address changes, reconnecting can take 30 seconds or more if the
  first attempt fails.
- Subnet masks aren't checked for being valid masks.
