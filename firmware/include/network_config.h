#ifndef NETWORK_CONFIG_H
#define NETWORK_CONFIG_H

#pragma once

#include <Arduino.h>

#if __has_include("secrets.h")
    #include "secrets.h"
#else
    #error "Copy include/secrets.example.h to include/secrets.h and fill in your own values."
#endif

/*
 * NTP / timezone (UK with automatic BST)
 */

constexpr char NTP_SERVER[] = "pool.ntp.org";
constexpr char TIMEZONE[]   = "GMT0BST,M3.5.0/1,M10.5.0";

constexpr uint32_t NTP_SYNC_TIMEOUT_MS = 10000UL;

/*
 * WiFi reconnect
 */

constexpr uint32_t WIFI_RECONNECT_INTERVAL_MS = 30000UL;

// Wait this long after the address settings change before reconnecting, so
// the web page that saved them still gets its reply
constexpr uint32_t WIFI_ADDRESS_CHANGE_DELAY_MS = 1000UL;

/*
 * Over-the-air updates. The board answers on <OTA_HOSTNAME>.local, and an
 * upload is only accepted with OTA_PASSWORD from secrets.h.
 */

constexpr char OTA_HOSTNAME[] = "led-stairs";

/*
 * Local web server, at http://<OTA_HOSTNAME>.local
 */

constexpr uint16_t WEB_SERVER_PORT = 80;

/*
 * The web server runs in its own task on core 0; the main loop has core 1.
 * The watchdog reboots the board if core 0's idle task gets no time for 5
 * seconds. The server sleeps while it waits for a browser, so it can sit just
 * above idle, but a handler must never wait in a busy loop.
 */

constexpr BaseType_t  WEB_TASK_CORE        = 0;
constexpr UBaseType_t WEB_TASK_PRIORITY    = tskIDLE_PRIORITY + 1;
constexpr uint32_t    WEB_TASK_STACK_BYTES = 8192;

// The board has 16 sockets in total. The server uses 3 more for itself, and
// OTA, NTP and the sun lookup need some too.
constexpr uint16_t WEB_MAX_CONNECTIONS = 8;

// A browser that stops halfway through a request holds up the others this long
constexpr uint16_t WEB_STALL_TIMEOUT_S = 3;

constexpr size_t WEB_MAX_HEADER_BYTES = 2048;
constexpr size_t WEB_MAX_BODY_BYTES   = 1024;

/*
 * Daily refresh. Once a day at this local time, fetch fresh NTP time and then
 * the day's sunrise and sunset. It also runs once as soon as WiFi first connects.
 * A failed refresh is retried after the retry interval.
 */

constexpr uint8_t DAILY_REFRESH_HOUR   = 3;
constexpr uint8_t DAILY_REFRESH_MINUTE = 0;

constexpr uint32_t REFRESH_RETRY_INTERVAL_MS = 5UL * 60UL * 1000UL;

/*
 * Automatic daylight. When on, lights are allowed from sunset to sunrise as
 * reported by api.sunrisesunset.io for SUN_LATITUDE and SUN_LONGITUDE in
 * secrets.h. The API answers in the location's own local time, so TIMEZONE
 * above must match the location.
 */

constexpr bool AUTOMATIC_DAYLIGHT = true;

constexpr char     SUN_API_URL[]      = "https://api.sunrisesunset.io/json";
constexpr uint32_t SUN_API_TIMEOUT_MS = 5000UL;

/*
 * Night window — sensor animations only run inside this period (24 h clock).
 * Crosses midnight when NIGHT_START > NIGHT_END (e.g. 18:00 → 07:00).
 * Used when AUTOMATIC_DAYLIGHT is off, or until the first sun lookup succeeds.
 */

/*
 * Test builds (the esp32-s3-devkitc-1-test-ota environment) ignore the night
 * window entirely, so the stairs respond at any time of day.
 */

#ifdef STAIRS_TEST_MODE
constexpr bool IGNORE_NIGHT_WINDOW = true;
#else
constexpr bool IGNORE_NIGHT_WINDOW = false;
#endif

constexpr uint8_t NIGHT_START_HOUR   = 20;
constexpr uint8_t NIGHT_START_MINUTE = 0;
constexpr uint8_t NIGHT_END_HOUR     = 6;
constexpr uint8_t NIGHT_END_MINUTE   = 0;

#endif
