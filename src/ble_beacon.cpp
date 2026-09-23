#include "ble_beacon.h"

#include <Arduino.h>
#include <NimBLEDevice.h>
#include "config.h"

void ble_begin() {
  NimBLEDevice::init((String(Config::BLE_NAME_PREFIX) + Config::checkpointId()).c_str());
  NimBLEDevice::setPower(ESP_PWR_LVL_P9);
  ble_set_state(STATE_INACTIVE);
}

void ble_set_state(CheckpointState state) {
  NimBLEAdvertising* advertising = NimBLEDevice::getAdvertising();
  advertising->stop();
  NimBLEAdvertisementData data;
  const String name = String(Config::BLE_NAME_PREFIX) + Config::checkpointId();
  data.setName(std::string(name.c_str()));
  data.setCompleteServices(NimBLEUUID(Config::BLE_SERVICE_UUID));
  uint8_t manufacturer[7] = {
      'T', 'R', Config::PROTOCOL_VERSION,
      static_cast<uint8_t>(TREASURE_CHECKPOINT_ID & 0xFF),
      static_cast<uint8_t>((TREASURE_CHECKPOINT_ID >> 8) & 0xFF),
      static_cast<uint8_t>(state), 0};
  data.setManufacturerData(std::string(reinterpret_cast<char*>(manufacturer), sizeof(manufacturer)));
  advertising->setAdvertisementData(data);
  advertising->start();
}
