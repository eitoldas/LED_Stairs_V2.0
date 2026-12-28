#include <Arduino.h>
#include <ArduinoJson.h>
#include <ESPmDNS.h>
#include <WiFi.h>

#include "logger.h"
#include "network_config.h"
#include "settings_store.h"
#include "web_interface.h"
#include "serial_page.h"
#include "web_page.h"

static String clockText(uint16_t minutes)
{
    char text[8];
    snprintf(text, sizeof(text), "%02u:%02u", minutes / 60, minutes % 60);
    return String(text);
}

static String clockText(uint8_t hour, uint8_t minute)
{
    return clockText((uint16_t)(hour * 60 + minute));
}

// A missing field leaves the current value alone; a present one must be a
// whole number from 0 to max.
static bool readNumber(JsonVariantConst value, uint32_t max, uint32_t& out)
{
    if (value.isNull())
    {
        return true;
    }

    if (!value.is<long>())
    {
        return false;
    }

    long number = value.as<long>();
    if (number < 0 || (uint32_t)number > max)
    {
        return false;
    }

    out = (uint32_t)number;
    return true;
}

// A missing field leaves the address alone, an empty string clears it, and
// anything else must be a dotted IPv4 address.
static bool readAddress(JsonVariantConst value, uint32_t& out)
{
    if (value.isNull())
    {
        return true;
    }

    const char* text = value.as<const char*>();
    if (text == nullptr)
    {
        return false;
    }

    if (text[0] == '\0')
    {
        out = 0;
        return true;
    }

    IPAddress address;
    if (!address.fromString(text))
    {
        return false;
    }

    out = (uint32_t)address;
    return true;
}

static String addressText(uint32_t address)
{
    return (address != 0) ? IPAddress(address).toString() : String();
}

static bool readClock(JsonVariantConst value, uint8_t& hour, uint8_t& minute)
{
    if (value.isNull())
    {
        return true;
    }

    unsigned h = 0;
    unsigned m = 0;
    const char* text = value.as<const char*>();

    if (text == nullptr || sscanf(text, "%u:%u", &h, &m) != 2 || h > 23 || m > 59)
    {
        return false;
    }

    hour   = (uint8_t)h;
    minute = (uint8_t)m;
    return true;
}

// Reads the whole body, which can arrive in pieces, and ends it with a zero.
// The buffer must have room for content_len + 1 bytes.
static bool readBody(httpd_req_t* request, char* buffer)
{
    size_t received = 0;
    while (received < request->content_len)
    {
        int count = httpd_req_recv(request, buffer + received, request->content_len - received);
        if (count <= 0)
        {
            return false;
        }
        received += count;
    }

    buffer[received] = '\0';
    return true;
}

void WebInterface::init(const DeviceInfo* deviceInfo,
                        const CurrentSensor* currentSensor,
                        const ConnectionManager* connectionManager)
{
    m_deviceInfo        = deviceInfo;
    m_currentSensor     = currentSensor;
    m_connectionManager = connectionManager;
}

void WebInterface::update()
{
    if (!m_started && m_connectionManager->isConnected())
    {
        start();
    }
}

template <esp_err_t (WebInterface::*Handler)(httpd_req_t*)>
void WebInterface::addRoute(const char* path, httpd_method_t method)
{
    httpd_uri_t route = {};
    route.uri      = path;
    route.method   = method;
    route.user_ctx = this;
    route.handler  = [](httpd_req_t* request) -> esp_err_t
    {
        WebInterface* self = static_cast<WebInterface*>(request->user_ctx);
        return (self->*Handler)(request);
    };

    httpd_register_uri_handler(m_server, &route);
}

void WebInterface::start()
{
    m_started = true;

    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.server_port       = WEB_SERVER_PORT;
    config.core_id           = WEB_TASK_CORE;
    config.task_priority     = WEB_TASK_PRIORITY;
    config.stack_size        = WEB_TASK_STACK_BYTES;
    config.max_open_sockets  = WEB_MAX_CONNECTIONS;
    config.lru_purge_enable  = true;    // When full, drop the least recently used connection
    config.max_req_hdr_len   = WEB_MAX_HEADER_BYTES;
    config.recv_wait_timeout = WEB_STALL_TIMEOUT_S;
    config.send_wait_timeout = WEB_STALL_TIMEOUT_S;

    esp_err_t error = httpd_start(&m_server, &config);
    if (error != ESP_OK)
    {
        Log.printf("Web: could not start the server (%s)\n", esp_err_to_name(error));
        return;
    }

    addRoute<&WebInterface::handleRoot>("/", HTTP_GET);
    addRoute<&WebInterface::handleSerialPage>("/serial", HTTP_GET);
    addRoute<&WebInterface::handleStatus>("/api/status", HTTP_GET);
    addRoute<&WebInterface::handleGetSettings>("/api/settings", HTTP_GET);
    addRoute<&WebInterface::handleSaveSettings>("/api/settings", HTTP_POST);
    addRoute<&WebInterface::handleRestoreDefaults>("/api/settings/defaults", HTTP_POST);
    addRoute<&WebInterface::handleLogs>("/api/logs", HTTP_GET);

    MDNS.addService("http", "tcp", WEB_SERVER_PORT);

    Log.printf("Web: serving on http://%s.local (%s)", OTA_HOSTNAME, WiFi.localIP().toString().c_str());
    Log.println();
}

esp_err_t WebInterface::handleRoot(httpd_req_t* request)
{
    return sendPage(request, WEB_PAGE);
}

esp_err_t WebInterface::handleSerialPage(httpd_req_t* request)
{
    return sendPage(request, SERIAL_PAGE);
}

esp_err_t WebInterface::handleStatus(httpd_req_t* request)
{
    JsonDocument doc;

    doc["firmware"]    = m_deviceInfo->firmwareVersion();
    doc["hardware"]    = m_deviceInfo->hardwareVersion();
    doc["built"]       = m_deviceInfo->buildTimestamp();
    doc["deviceId"]    = m_deviceInfo->deviceId();
    doc["resetReason"] = m_deviceInfo->resetReason();

    doc["uptimeSeconds"] = millis() / 1000;
    doc["wifiRssi"]      = WiFi.RSSI();
    doc["ip"]            = WiFi.localIP().toString();

    struct tm timeinfo {};
    if (m_connectionManager->getLocalTime(&timeinfo))
    {
        char text[9];
        strftime(text, sizeof(text), "%H:%M:%S", &timeinfo);
        doc["time"] = text;
    }
    else
    {
        doc["time"] = nullptr;
    }

    if (m_connectionManager->hasSunTimes())
    {
        doc["sunrise"] = clockText(m_connectionManager->sunriseMinutes());
        doc["sunset"]  = clockText(m_connectionManager->sunsetMinutes());
    }
    else
    {
        doc["sunrise"] = nullptr;
        doc["sunset"]  = nullptr;
    }

    doc["lightsAllowed"] = m_connectionManager->isLightsAllowed();
    doc["testBuild"]     = IGNORE_NIGHT_WINDOW;

    doc["amps"]  = serialized(String(m_currentSensor->amps(), 2));
    doc["watts"] = serialized(String(m_currentSensor->watts(), 1));

    return sendJson(request, doc);
}

esp_err_t WebInterface::handleGetSettings(httpd_req_t* request)
{
    return sendSettings(request);
}

esp_err_t WebInterface::handleSaveSettings(httpd_req_t* request)
{
    char body[WEB_MAX_BODY_BYTES + 1];
    if (request->content_len > WEB_MAX_BODY_BYTES)
    {
        return sendBadRequest(request, "Request is too long");
    }

    if (!readBody(request, body))
    {
        return ESP_FAIL;    // Closes the connection
    }

    JsonDocument doc;
    if (deserializeJson(doc, body) || !doc.is<JsonObject>())
    {
        return sendBadRequest(request, "Body must be a JSON object");
    }

    StairSettings settings = Settings.get();

    uint32_t stepDelayMs = settings.stepDelayMs;
    uint32_t holdDelayMs = settings.holdDelayMs;

    bool ok = readNumber(doc["stepDelayMs"],         UINT16_MAX, stepDelayMs)
           && readNumber(doc["holdDelayMs"],         UINT16_MAX, holdDelayMs)
           && readNumber(doc["retriggerCooldownMs"], UINT32_MAX, settings.retriggerCooldownMs)
           && readNumber(doc["exitOffsetMs"],        UINT32_MAX, settings.exitOffsetMs)
           && readClock(doc["nightStart"], settings.nightStartHour, settings.nightStartMinute)
           && readClock(doc["nightEnd"],   settings.nightEndHour,   settings.nightEndMinute)
           && readAddress(doc["staticIp"], settings.staticIp)
           && readAddress(doc["gateway"],  settings.gateway)
           && readAddress(doc["subnet"],   settings.subnet)
           && readAddress(doc["dns"],      settings.dns);

    if (!doc["automaticDaylight"].isNull())
    {
        ok = ok && doc["automaticDaylight"].is<bool>();
        settings.automaticDaylight = doc["automaticDaylight"].as<bool>();
    }

    settings.stepDelayMs = (uint16_t)stepDelayMs;
    settings.holdDelayMs = (uint16_t)holdDelayMs;

    if (!ok || !Settings.save(settings))
    {
        return sendBadRequest(request, "One or more settings are missing a valid value or out of range");
    }

    return sendSettings(request);
}

esp_err_t WebInterface::handleRestoreDefaults(httpd_req_t* request)
{
    Settings.restoreDefaults();
    return sendSettings(request);
}

esp_err_t WebInterface::sendSettings(httpd_req_t* request)
{
    const StairSettings settings = Settings.get();
    JsonDocument doc;

    doc["stepDelayMs"]         = settings.stepDelayMs;
    doc["holdDelayMs"]         = settings.holdDelayMs;
    doc["retriggerCooldownMs"] = settings.retriggerCooldownMs;
    doc["exitOffsetMs"]        = settings.exitOffsetMs;
    doc["automaticDaylight"]   = settings.automaticDaylight;
    doc["nightStart"]          = clockText(settings.nightStartHour, settings.nightStartMinute);
    doc["nightEnd"]            = clockText(settings.nightEndHour, settings.nightEndMinute);
    doc["staticIp"]            = addressText(settings.staticIp);
    doc["gateway"]             = addressText(settings.gateway);
    doc["subnet"]              = addressText(settings.subnet);
    doc["dns"]                 = addressText(settings.dns);

    return sendJson(request, doc);
}

esp_err_t WebInterface::sendBadRequest(httpd_req_t* request, const char* message)
{
    JsonDocument doc;
    doc["error"] = message;

    httpd_resp_set_status(request, HTTPD_400);
    return sendJson(request, doc);
}

esp_err_t WebInterface::sendPage(httpd_req_t* request, const char* page)
{
    httpd_resp_set_type(request, "text/html");
    return httpd_resp_sendstr(request, page);
}

esp_err_t WebInterface::sendJson(httpd_req_t* request, const JsonDocument& doc)
{
    String body;
    serializeJson(doc, body);

    httpd_resp_set_type(request, "application/json");
    return httpd_resp_send(request, body.c_str(), body.length());
}

// Returns the log lines a browser hasn't seen yet. Lines are numbered by the
// logger's running total: a client passes back the "total" it last received
// as ?since=, and gets only newer lines. If it fell further behind than the
// buffer holds, "missed" says how many lines it lost.
esp_err_t WebInterface::handleLogs(httpd_req_t* request)
{
    uint32_t total = Log.totalLines();

    char query[32];
    char sinceText[12];
    uint32_t since = 0;
    if (httpd_req_get_url_query_str(request, query, sizeof(query)) == ESP_OK
        && httpd_query_key_value(query, "since", sinceText, sizeof(sinceText)) == ESP_OK)
    {
        since = strtoul(sinceText, nullptr, 10);
    }

    if (since > total)
    {
        since = 0;
    }

    // Lines older than the buffer holds are gone, so don't look for them
    uint32_t first = (total - since > LOG_LINE_COUNT) ? total - LOG_LINE_COUNT : since;
    uint32_t sent  = 0;

    JsonDocument doc;
    JsonArray lines = doc["lines"].to<JsonArray>();
    char line[LOG_LINE_LENGTH];

    // The main loop can log meanwhile and overwrite a line before it's copied
    for (uint32_t number = first; number < total; number++)
    {
        if (Log.copyLine(number, line))
        {
            lines.add(line);
            sent++;
        }
    }

    doc["total"]  = total;
    doc["missed"] = total - since - sent;

    return sendJson(request, doc);
}
