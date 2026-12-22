#pragma once

#include "ntp_driver.h"
#include "sun_times_driver.h"
#include "wifi_driver.h"

class ConnectionManager
{
public:
    void init();
    void update();

    bool isConnected() const;
    bool isLightsAllowed() const;
    bool isTimeSynced() const;
    bool getLocalTime(struct tm* timeinfo) const;

    bool     hasSunTimes() const;
    uint16_t sunriseMinutes() const;
    uint16_t sunsetMinutes() const;

private:
    bool isRefreshDue() const;
    void refresh();
    void startOta();
    void checkAddressSettings();
    static WiFiAddress addressFromSettings();

    bool isWithinNightWindow(const struct tm& timeinfo) const;

    WiFiDriver     m_wifiDriver;
    NTPDriver      m_ntpDriver;
    SunTimesDriver m_sunTimesDriver;

    int      m_lastRefreshDay = -1;
    bool     m_hasAttempted   = false;
    uint32_t m_lastAttemptMs  = 0;

    bool m_otaStarted = false;

    WiFiAddress m_address;
    bool        m_addressChangePending = false;
    uint32_t    m_addressChangedMs     = 0;
};
