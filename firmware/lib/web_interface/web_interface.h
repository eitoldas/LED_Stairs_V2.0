#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>
#include <esp_http_server.h>

#include "connection_manager.h"
#include "current_sensor.h"
#include "device_info.h"
#include "network_config.h"

/*
 * Small local web server: a status page plus the editable settings. It starts
 * once WiFi is connected and is reachable at http://<OTA_HOSTNAME>.local.
 *
 * init() and update() belong to the main loop, which only starts the server.
 * Requests are then handled one at a time in the server's own task on the other
 * core, so everything the handle...() methods use must be safe to share with the
 * main loop.
 */

class WebInterface
{
public:
    void init(const DeviceInfo* deviceInfo,
              const CurrentSensor* currentSensor,
              const ConnectionManager* connectionManager);
    void update();

private:
    void start();

    // The server only takes plain functions, so each route gets a small static
    // one that passes the request on to the member function
    template <esp_err_t (WebInterface::*Handler)(httpd_req_t*)>
    void addRoute(const char* path, httpd_method_t method);

    esp_err_t handleRoot(httpd_req_t* request);
    esp_err_t handleSerialPage(httpd_req_t* request);
    esp_err_t handleStatus(httpd_req_t* request);
    esp_err_t handleGetSettings(httpd_req_t* request);
    esp_err_t handleSaveSettings(httpd_req_t* request);
    esp_err_t handleRestoreDefaults(httpd_req_t* request);
    esp_err_t handleLogs(httpd_req_t* request);

    static esp_err_t sendPage(httpd_req_t* request, const char* page);
    static esp_err_t sendJson(httpd_req_t* request, const JsonDocument& doc);
    static esp_err_t sendSettings(httpd_req_t* request);
    static esp_err_t sendBadRequest(httpd_req_t* request, const char* message);

    httpd_handle_t m_server = nullptr;

    const DeviceInfo*        m_deviceInfo        = nullptr;
    const CurrentSensor*     m_currentSensor     = nullptr;
    const ConnectionManager* m_connectionManager = nullptr;

    bool m_started = false;
};
