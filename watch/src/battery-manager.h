#pragma once

#include <atomic>
#include <Arduino.h>

class BatteryManager
{
private:
  static uint8_t lipo_lut[101];
  static uint8_t adc_pin;
  static bool is_init;
  static std::atomic<uint32_t> millivolts;
  static std::atomic<float> voltage;
  static std::atomic<uint8_t> battery_percentage;
  static void millivoltAnalyzerTask(void *);
  static void voltageAnalyzerTask(void *);
  static QueueHandle_t adcpin_mutex;

public:
  static void init(uint8_t);
  static uint8_t getBatteryPercentage();
  static float getBatteryVoltage();
};