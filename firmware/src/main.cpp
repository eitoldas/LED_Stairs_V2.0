#include <Arduino.h>

#include "config.h"
#include "connection_manager.h"
#include "current_sensor.h"
#include "device_info.h"
#include "logger.h"
#include "network_config.h"
#include "settings_store.h"
#include "stairs_manager.h"
#include "web_interface.h"

ConnectionManager connectionManager;
CurrentSensor     currentSensor;
DeviceInfo        deviceInfo;
StairsManager     stairsManager;
WebInterface      webInterface;

void setup()
{
    Serial.begin(SERIAL_BAUD);
    Log.init(Serial);

    deviceInfo.init();
    deviceInfo.print(Log);

    if (IGNORE_NIGHT_WINDOW)
    {
        Log.println("TEST BUILD: night window ignored, lights respond at any time");
    }

    Settings.init();

    currentSensor.init(CURRENT_SENSE_PIN, LOAD_VOLTAGE);

    connectionManager.init();
    stairsManager.init(&connectionManager);
    webInterface.init(&deviceInfo, &currentSensor, &connectionManager);
}

void loop()
{
    connectionManager.update();
    stairsManager.update();
    currentSensor.update();
    webInterface.update();
}
