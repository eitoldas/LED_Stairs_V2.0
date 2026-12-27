#pragma once

#include <Arduino.h>
#include <atomic>

class SunTimesDriver
{
public:
    void init(double latitude, double longitude);

    bool fetch();

    bool     hasTimes() const;
    uint16_t sunriseMinutes() const;
    uint16_t sunsetMinutes() const;

private:
    double m_latitude  = 0.0;
    double m_longitude = 0.0;

    // Written by the main loop, also read by the web task. m_hasTimes is set
    // last, so once it is true the times are valid.
    std::atomic<bool>     m_hasTimes{false};
    std::atomic<uint16_t> m_sunriseMinutes{0};
    std::atomic<uint16_t> m_sunsetMinutes{0};
};
