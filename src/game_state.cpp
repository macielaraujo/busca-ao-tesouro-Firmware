#include "game_state.h"

#include "ble_beacon.h"
#include "config.h"
#include "indicators.h"
#include "mqtt_manager.h"

static GameStateData game = {};

static void game_task(void*);
static void game_handle_event(GameEvent event);
static void game_change_state(CheckpointState next);

void game_begin() {
  game.queue = xQueueCreate(16, sizeof(GameEvent));
  game.connectivity = xEventGroupCreate();
  game.state = STATE_INACTIVE;
  game.pendingSinceMs = 0;
  ble_set_state(game.state);
  xTaskCreatePinnedToCore(game_task, "TaskGameState", 4096, nullptr, 4, nullptr, 1);
}

bool game_post_event(GameEvent event, TickType_t wait) {
  return game.queue != nullptr && xQueueSend(game.queue, &event, wait) == pdTRUE;
}

CheckpointState game_get_state() { return game.state; }
EventGroupHandle_t game_get_connectivity() { return game.connectivity; }

static void game_task(void*) {
  GameEvent event;
  for (;;) {
    if (xQueueReceive(game.queue, &event, pdMS_TO_TICKS(200)) == pdTRUE) game_handle_event(event);
    if (game.state == STATE_CAPTURE_PENDING && millis() - game.pendingSinceMs >= Config::CAPTURE_ACK_TIMEOUT_MS) {
      Serial.println("Capture confirmation timed out");
      mqtt_cancel_capture();
      game_change_state(STATE_ACTIVE);
    }
  }
}

static void game_change_state(CheckpointState next) {
  if (game.state == next) return;
  game.state = next;
  if (next == STATE_ACTIVE) xEventGroupSetBits(game.connectivity, BIT_GAME_ACTIVE);
  else xEventGroupClearBits(game.connectivity, BIT_GAME_ACTIVE);
  ble_set_state(next);
  mqtt_publish_status();
  Serial.printf("Checkpoint state: %s\n", state_name(next));
}

static void game_handle_event(GameEvent event) {
  switch (event.type) {
    case EVENT_WIFI_CONNECTED:
      xEventGroupSetBits(game.connectivity, BIT_WIFI_OK);
      break;
    case EVENT_WIFI_DISCONNECTED:
      xEventGroupClearBits(game.connectivity, BIT_WIFI_OK | BIT_MQTT_OK);
      break;
    case EVENT_MQTT_UP:
      xEventGroupSetBits(game.connectivity, BIT_MQTT_OK);
      mqtt_publish_status();
      break;
    case EVENT_MQTT_DOWN:
      xEventGroupClearBits(game.connectivity, BIT_MQTT_OK);
      break;
    case EVENT_CMD_ACTIVATE:
      if (game.state != STATE_COMPLETED) game_change_state(STATE_ACTIVE);
      break;
    case EVENT_CMD_DEACTIVATE:
    case EVENT_CMD_RESET:
      mqtt_cancel_capture();
      game_change_state(STATE_INACTIVE);
      break;
    case EVENT_BUTTON_PRESSED:
      if (game.state != STATE_ACTIVE) {
        if (game.state == STATE_INACTIVE) indicators_flash_button();
        Serial.printf("Button ignored in %s\n", state_name(game.state));
        break;
      }
      game.pendingSinceMs = event.receivedAtMs;
      game_change_state(STATE_CAPTURE_PENDING);
      if (!mqtt_publish_capture(event.receivedAtMs)) {
        Serial.println("Capture queue full; returning to ACTIVE");
        game_change_state(STATE_ACTIVE);
      }
      break;
    case EVENT_CMD_CAPTURE_ACK:
      if (game.state == STATE_CAPTURE_PENDING) game_change_state(event.accepted ? STATE_COMPLETED : STATE_ACTIVE);
      break;
  }
}
