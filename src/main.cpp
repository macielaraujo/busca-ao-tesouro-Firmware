#include <Arduino.h>
#include "ble_beacon.h"
#include "button.h"
#include "game_state.h"
#include "indicators.h"
#include "mqtt_manager.h"
#include "wifi_manager.h"

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\nTreasure checkpoint booting");
  ble_begin();
  game_begin();
  indicators_begin();
  button_begin();
  wifi_begin();
  mqtt_begin();
}

void loop() { vTaskDelay(portMAX_DELAY); }
