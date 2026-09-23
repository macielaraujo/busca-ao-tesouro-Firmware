#pragma once

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/event_groups.h>
#include <freertos/queue.h>
#include "types.h"

constexpr EventBits_t BIT_WIFI_OK = BIT0;
constexpr EventBits_t BIT_MQTT_OK = BIT1;
constexpr EventBits_t BIT_GAME_ACTIVE = BIT2;

typedef struct {
  QueueHandle_t queue;
  EventGroupHandle_t connectivity;
  volatile CheckpointState state;
  uint32_t pendingSinceMs;
} GameStateData;

void game_begin();
bool game_post_event(GameEvent event, TickType_t wait = 0);
CheckpointState game_get_state();
EventGroupHandle_t game_get_connectivity();
