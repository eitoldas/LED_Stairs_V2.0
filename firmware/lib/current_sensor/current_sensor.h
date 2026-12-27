#pragma once

#include <Arduino.h>
#include <atomic>

class CurrentSensor
{
public:
    void init(uint8_t pin, float loadVoltage);
    void update();

    float amps() const;
    float watts() const;

private:
    void sample();

    uint8_t  m_pin         = 0;
    float    m_loadVoltage = 0.0f;

    uint32_t m_lastSampleMs = 0;

    // Written by the main loop, read by the web task
    std::atomic<float> m_amps{0.0f};
};
