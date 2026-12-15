#include <string>
#include <cstdio>
#include "vars.h"
#include "battery-manager.h"

// Battery percentage as a string

std::string battery_percentage;

extern "C" const char *get_var_battery_percentage()
{
    battery_percentage = static_cast<std::string>(std::to_string(BatteryManager::getBatteryPercentage()) + "%");
    return battery_percentage.c_str();
}

// Integer form of battery percentage

extern "C" int32_t get_var_battery_percentage_int()
{
    return static_cast<int32_t>(BatteryManager::getBatteryPercentage());
}

// String form of battery voltage

extern "C" const char *get_var_battery_voltage_string()
{
    float voltage = BatteryManager::getBatteryVoltage();
    static char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "%.2f V", voltage);
    return buffer;
}
