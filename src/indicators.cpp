#include "indicators.h"

#include <Arduino.h>
#include "config.h"
#include "game_state.h"

static void indicators_task(void*);
static TaskHandle_t indicatorsTask = nullptr;

void indicators_begin() {
  pinMode(Config::LED_PIN, OUTPUT);
  digitalWrite(Config::LED_PIN, LOW);
  if (Config::BUZZER_PIN >= 0) pinMode(Config::BUZZER_PIN, OUTPUT);
  xTaskCreatePinnedToCore(indicators_task, "TaskIndicators", 2048, nullptr, 1, &indicatorsTask, 1);
}

void indicators_flash_button() {
  if (indicatorsTask != nullptr) xTaskNotifyGive(indicatorsTask);
}

static void indicators_task(void*) {
  constexpr uint32_t flashHalfPeriodMs = 100;
  constexpr uint32_t flashDurationMs = 4 * flashHalfPeriodMs;
  uint32_t flashStartedAt = millis() - flashDurationMs;
  for (;;) {
    const uint32_t now = millis();
    const bool buttonPressed = ulTaskNotifyTake(pdTRUE, 0) != 0;
    bool on = false;
    switch (game_get_state()) {
      case STATE_INACTIVE: {
        if (buttonPressed) flashStartedAt = now;
        const uint32_t elapsed = now - flashStartedAt;
        on = elapsed < flashDurationMs ? (elapsed / flashHalfPeriodMs) % 2 == 0 : (now / 1500) % 2 == 0;
        break;
      }
      case STATE_ACTIVE: on = (now / 500) % 2 == 0; break;
      case STATE_CAPTURE_PENDING: on = (now / 120) % 2 == 0; break;
      case STATE_COMPLETED: on = true; break;
    }
    digitalWrite(Config::LED_PIN, on ? HIGH : LOW);
    vTaskDelay(pdMS_TO_TICKS(50));
  }
}
