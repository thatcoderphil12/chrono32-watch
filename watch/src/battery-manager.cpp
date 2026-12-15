#include <Arduino.h>
#include <battery-manager.h>
#include <atomic>
#include <cmath>

void BatteryManager::init(uint8_t input_pin)
{
  if (!is_init)
  {
    adc_pin = input_pin;
    analogReadResolution(12);
    analogSetPinAttenuation(adc_pin, ADC_11db);
    is_init = true;
    adcpin_mutex = xSemaphoreCreateMutex();

    xTaskCreatePinnedToCore(
        millivoltAnalyzerTask,
        "millivoltAnalyzer",
        2048,
        NULL,
        10,
        NULL,
        0);

    xTaskCreatePinnedToCore(
        voltageAnalyzerTask,
        "voltageAnalyzer",
        2048,
        NULL,
        9,
        NULL,
        0);
  }
}

uint8_t BatteryManager::getBatteryPercentage()
{
  if (is_init)
  {
    return battery_percentage;
  }

  else
    return 0;
}

void BatteryManager::millivoltAnalyzerTask(void *pvParameters)
{
  vTaskDelay(pdMS_TO_TICKS(250));
  millivolts = (analogReadMilliVolts(adc_pin) * 3);
  while (true)
  {
    for (int i = 0; i < 4; i++)
    {
      if (xSemaphoreTake(adcpin_mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        millivolts = ((millivolts * 19) + (analogReadMilliVolts(adc_pin) * 3)) / 20;
        xSemaphoreGive(adcpin_mutex);
      }
      vTaskDelay(pdMS_TO_TICKS(250));
    }

    uint32_t intern_millivolts = millivolts;

    if (intern_millivolts < 3200)
    {
      intern_millivolts = 3200;
    }

    else if (intern_millivolts > 4200)
    {
      intern_millivolts = 4200;
    }

    intern_millivolts = static_cast<uint32_t>(std::round(intern_millivolts / 10.0f) * 10);

    battery_percentage = lipo_lut[((intern_millivolts / 10) - 320)];
  }
}

void BatteryManager::voltageAnalyzerTask(void *pvParameters)
{
  vTaskDelay(pdMS_TO_TICKS(250));
  voltage = (analogReadMilliVolts(adc_pin) * 3) / 1000.0f;
  while (true)
  {
    uint32_t mvoltage10 = 0;
    for (int i = 0; i < 10; i++)
    {
      if (xSemaphoreTake(adcpin_mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        mvoltage10 += (analogReadMilliVolts(adc_pin) * 3);
        xSemaphoreGive(adcpin_mutex);
      }
      vTaskDelay(pdMS_TO_TICKS(250));
    }
    voltage = (mvoltage10 / 10) / 1000.0f;
  }
}

float BatteryManager::getBatteryVoltage() {
  if(is_init) return voltage;
  else return 0;
}

uint8_t BatteryManager::adc_pin = 1;
bool BatteryManager::is_init = false;
std::atomic<uint32_t> BatteryManager::millivolts = 0;
std::atomic<uint8_t> BatteryManager::battery_percentage = 0;
std::atomic<float> BatteryManager::voltage = 0;
QueueHandle_t BatteryManager::adcpin_mutex = NULL;
uint8_t BatteryManager::lipo_lut[101] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 2, 2, 3, 3, 4, 4, 5, 6, 7, 8, 9, 10, 12, 13, 15, 16, 18, 20, 22, 24, 26, 28, 30, 33, 35, 37, 40, 42, 44, 47, 49, 51, 53, 56, 58, 60, 62, 64, 66, 68, 70, 71, 73, 75, 76, 78, 79, 81, 82, 83, 84, 86, 87, 88, 89, 90, 91, 92, 93, 93, 94, 95, 96, 96, 97, 98, 98, 99, 99, 100};