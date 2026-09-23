#include "indicators.h"

#include <Arduino.h>
#include "config.h"
#include "game_state.h"

static void indicators_task(void*);

void indicators_begin() {
  pinMode(Config::LED_PIN, OUTPUT);
  digitalWrite(Config::LED_PIN, LOW);
  if (Config::BUZZER_PIN >= 0) pinMode(Config::BUZZER_PIN, OUTPUT);
  xTaskCreatePinnedToCore(indicators_task, "TaskIndicators", 2048, nullptr, 1, nullptr, 1);
}

static void indicators_task(void*) {
  for (;;) {
    const uint32_t now = millis();
    bool on = false;
    switch (game_get_state()) {
      case STATE_INACTIVE: on = (now / 1500) % 2 == 0; break;
      case STATE_ACTIVE: on = (now / 500) % 2 == 0; break;
      case STATE_CAPTURE_PENDING: on = (now / 120) % 2 == 0; break;
      case STATE_COMPLETED: on = true; break;
    }
    digitalWrite(Config::LED_PIN, on ? HIGH : LOW);
    vTaskDelay(pdMS_TO_TICKS(50));
  }
}
