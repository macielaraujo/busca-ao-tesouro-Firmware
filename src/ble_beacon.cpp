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
  // Um anúncio BLE comporta só 31 bytes: flags (3) + nome (15) + manufacturer (9) = 27.
  // O UUID de 128 bits (18 bytes) vai na scan response para não estourar o limite.
  NimBLEAdvertisementData data;
  data.setFlags(BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP);
  const String name = String(Config::BLE_NAME_PREFIX) + Config::checkpointId();
  data.setName(std::string(name.c_str()));
  uint8_t manufacturer[7] = {
      'T', 'R', Config::PROTOCOL_VERSION,
      static_cast<uint8_t>(TREASURE_CHECKPOINT_ID & 0xFF),
      static_cast<uint8_t>((TREASURE_CHECKPOINT_ID >> 8) & 0xFF),
      static_cast<uint8_t>(state), 0};
  data.setManufacturerData(std::string(reinterpret_cast<char*>(manufacturer), sizeof(manufacturer)));
  advertising->setAdvertisementData(data);
  NimBLEAdvertisementData scanResponse;
  scanResponse.setCompleteServices(NimBLEUUID(Config::BLE_SERVICE_UUID));
  advertising->setScanResponseData(scanResponse);
  advertising->start();
}
