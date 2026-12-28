#pragma once

#include <Arduino.h>
#include <atomic>
#include <time.h>

class NTPDriver
{
public:
    void init(const char* server, const char* timezone);

    bool sync();

    bool isSynced() const;
    bool getLocalTime(struct tm* timeinfo) const;

private:
    const char* m_server   = nullptr;
    const char* m_timezone = nullptr;

    // Written by the main loop, also read by the web task
    std::atomic<bool> m_synced{false};
};
