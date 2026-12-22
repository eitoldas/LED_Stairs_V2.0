#include <Arduino.h>

#include "config.h"
#include "settings_store.h"
#include "stairs_manager.h"

StairsManager* StairsManager::instance = nullptr;

void StairsManager::init(ConnectionManager* connectionManager)
{
    instance = this;
    m_connectionManager = connectionManager;

    ledDriver.init(LED_PINS, NUM_LEDS);
    animationEngine.init(&ledDriver, NUM_LEDS);

    sensorDriver.init(SENSOR_A_PIN, SENSOR_B_PIN, Settings.get().retriggerCooldownMs, SENSOR_CONFIRM_MS, sensorTriggered);

    animationEngine.startStartup();
}

void StairsManager::update()
{
    const StairSettings& settings = Settings.get();
    animationEngine.setTiming(settings.stepDelayMs, settings.holdDelayMs);
    sensorDriver.setCooldown(settings.retriggerCooldownMs);

    animationEngine.update();

    if (m_sensorsBlocked && animationEngine.isStartupComplete())
    {
        m_sensorsBlocked = false;
    }

    if (m_sensorsBlocked)
    {
        sensorDriver.clearPending();
        return;
    }

    sensorDriver.update();

    if (!m_animationPending)
    {
        return;
    }

    m_animationPending = false;

    uint32_t now = millis();

    // The far sensor trips as the sweep finishes, so the first trigger from it
    // around that moment is the same walker leaving. Once that crossing is
    // accounted for, anything further is someone else.
    if (animationEngine.isRunActive()
        && m_pendingSensor != m_runSensor
        && !m_exitSeen
        && isWithinExitWindow(now))
    {
        m_exitSeen = true;
        return;
    }

    if (m_connectionManager != nullptr && !m_connectionManager->isLightsAllowed())
    {
        return;
    }

    m_runSensor    = m_pendingSensor;
    m_runStartedAt = now;
    m_exitSeen     = false;

    AnimationDirection direction = (m_pendingSensor == SensorID::SENSOR_A)
        ? AnimationDirection::Up
        : AnimationDirection::Down;

    animationEngine.scheduleRun(direction, now);
}

bool StairsManager::isWithinExitWindow(uint32_t now) const
{
    uint32_t expectedAt = m_runStartedAt + animationEngine.sweepDurationMs();
    int32_t  offset     = (int32_t)(now - expectedAt);

    return abs(offset) <= (int32_t)Settings.get().exitOffsetMs;
}

void StairsManager::sensorTriggered(SensorID sensor)
{
    instance->m_pendingSensor    = sensor;
    instance->m_animationPending = true;
}
