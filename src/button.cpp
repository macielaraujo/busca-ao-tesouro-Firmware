#include "button.h"

#include <Arduino.h>
#include "config.h"
#include "game_state.h"

static void button_task(void*);

void button_begin() {
  pinMode(Config::BUTTON_PIN, Config::BUTTON_ACTIVE_LOW ? INPUT_PULLUP : INPUT_PULLDOWN);
  xTaskCreatePinnedToCore(button_task, "TaskButton", 2048, nullptr, 5, nullptr, 1);
}

static void button_task(void*) {
  bool previous = digitalRead(Config::BUTTON_PIN);
  uint32_t changedAt = millis();
  for (;;) {
    const bool current = digitalRead(Config::BUTTON_PIN);
    if (current != previous) {
      previous = current;
      changedAt = millis();
    }
    const bool pressed = Config::BUTTON_ACTIVE_LOW ? !current : current;
    if (pressed && millis() - changedAt >= Config::BUTTON_DEBOUNCE_MS) {
      game_post_event({EVENT_BUTTON_PRESSED, false, millis()}, pdMS_TO_TICKS(5));
      while (Config::BUTTON_ACTIVE_LOW ? !digitalRead(Config::BUTTON_PIN) : digitalRead(Config::BUTTON_PIN)) {
        vTaskDelay(pdMS_TO_TICKS(10));
      }
      previous = digitalRead(Config::BUTTON_PIN);
      changedAt = millis();
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}
