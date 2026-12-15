#include <Arduino.h>
#include <NimBLEDevice.h>
#include "ble-server.h"
#include "battery-manager.h"

#define BLE_NAME "Chrono32"

// UUID for RTC related services
#define RTC_SERVICE_UUID "ccd187a1-f3be-464b-8a49-d989e9c104ce"
#define RTC_SYNC_CHARACTERISTIC_UUID "573c8962-c776-4016-a280-8daea13a01a8"

// UUID for battery related services
#define BATTERY_SERVICE_UUID "7ca2e9b6-d141-4c49-865a-497db7e25006"
#define BATTERY_PERCENTAGE_CHARACTERISTIC_UUID "a857a2af-8bca-489b-bb9d-9187ee991868"

QueueHandle_t rtcQueue;

class RTCUpdateCallbacks : public NimBLECharacteristicCallbacks
{
    void onWrite(NimBLECharacteristic *pRTCUpdate, NimBLEConnInfo &connInfo) override
    {
        std::string value = pRTCUpdate->getValue();

        if (value.length() > 0)
        {
            char buffer[19];
            strncpy(buffer, value.c_str(), sizeof(buffer) - 1);
            buffer[sizeof(buffer) - 1] = '\0';

            xQueueOverwrite(rtcQueue, buffer);
        }
    }
};

class BatteryUpdateCallbacks : public NimBLECharacteristicCallbacks
{
    void onRead(NimBLECharacteristic *pBatteryPercentage, NimBLEConnInfo &connInfo) override
    {
        uint8_t pct = static_cast<uint8_t>(BatteryManager::getBatteryPercentage());
        pBatteryPercentage->setValue(&pct, sizeof(pct));
    }
};

class ServerConnectionCallbacks : public NimBLEServerCallbacks
{
public:
    void onConnect(
        NimBLEServer *pServer,
        NimBLEConnInfo &connInfo) override
    {
        BLEServerManager::deviceConnected();
    }

    void onDisconnect(
        NimBLEServer *pServer,
        NimBLEConnInfo &connInfo,
        int reason) override
    {
        BLEServerManager::deviceDisconnected();
    }
};

bool BLEServerManager::isConnected = false;
bool BLEServerManager::isInit = false;
NimBLEAdvertising *BLEServerManager::advertising = nullptr;
NimBLEServer *BLEServerManager::server = nullptr;

BLEServerManager::BLEServerManager()
{
}

void BLEServerManager::init()
{
    rtcQueue = xQueueCreate(1, sizeof(char[19]));

    NimBLEDevice::init(BLE_NAME);

    NimBLEServer *pServer = NimBLEDevice::createServer();
    NimBLEService *pRTC = pServer->createService(RTC_SERVICE_UUID);
    NimBLEService *pBattery = pServer->createService(BATTERY_SERVICE_UUID);
    pServer->setCallbacks(new ServerConnectionCallbacks());
    server = pServer;

    NimBLECharacteristic *pRTCUpdate = pRTC->createCharacteristic(
        RTC_SYNC_CHARACTERISTIC_UUID,
        NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::WRITE);

    pRTCUpdate->setValue("Unset");
    pRTCUpdate->setCallbacks(new RTCUpdateCallbacks());

    NimBLECharacteristic *pBatteryPercentage = pBattery->createCharacteristic(
        BATTERY_PERCENTAGE_CHARACTERISTIC_UUID,
        NIMBLE_PROPERTY::READ);
    
    uint8_t initial_battery_pct = 0;
    pBatteryPercentage->setValue(&initial_battery_pct, sizeof(initial_battery_pct));
    pBatteryPercentage->setCallbacks(new BatteryUpdateCallbacks());

    NimBLEAdvertising *pAdvertising = NimBLEDevice::getAdvertising();
    pAdvertising->addServiceUUID(RTC_SERVICE_UUID);
    pAdvertising->addServiceUUID(BATTERY_SERVICE_UUID);
    pAdvertising->setName(BLE_NAME);
    pAdvertising->start();
    advertising = pAdvertising;
    isInit = true;
}

void BLEServerManager::deviceConnected()
{
    if (isInit)
    {
        isConnected = true;
    }
}

void BLEServerManager::deviceDisconnected()
{
    if (isInit)
    {
        isConnected = false;
        advertising->start();
    }
}

bool BLEServerManager::getIsConnected()
{
    if (isInit)
    {
        return isConnected;
    }
    else
    {
        return false;
    }
}

bool BLEServerManager::getIsAdvertising()
{
    if (isInit)
    {
        if (advertising->isAdvertising())
        {
            return true;
        }
        else
        {
            return false;
        }
    }
    else
    {
        return false;
    }
}

void BLEServerManager::toggleBLE()
{
    if (isInit)
    {
        switch (fetchBLEStates())
        {
        case BLEEnum::CONNECTED:
            if (server != nullptr)
            {
                for (uint16_t conn_id : server->getPeerDevices())
                {
                    server->disconnect(conn_id);
                }
            }
            advertising->stop();
            break;
        case BLEEnum::CONNECTING:
            advertising->stop();
            return;
        case BLEEnum::DISCONNECTED:
            advertising->start();
            return;
        }
    }
}

BLEEnum BLEServerManager::fetchBLEStates()
{
    if (isInit)
    {
        BLEEnum state;
        if (getIsConnected())
        {
            state = BLEEnum::CONNECTED;
        }
        else if (getIsAdvertising())
        {
            state = BLEEnum::CONNECTING;
        }
        else
        {
            state = BLEEnum::DISCONNECTED;
        }
        return state;
    }
    else
    {
        return BLEEnum::DISCONNECTED;
    }
}

BLEServerManager::~BLEServerManager()
{
}
