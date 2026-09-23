#pragma once

#include <Arduino.h>

typedef enum : uint8_t {
  STATE_INACTIVE,
  STATE_ACTIVE,
  STATE_CAPTURE_PENDING,
  STATE_COMPLETED,
} CheckpointState;

typedef enum : uint8_t {
  EVENT_BUTTON_PRESSED,
  EVENT_CMD_ACTIVATE,
  EVENT_CMD_DEACTIVATE,
  EVENT_CMD_RESET,
  EVENT_CMD_CAPTURE_ACK,
  EVENT_MQTT_UP,
  EVENT_MQTT_DOWN,
  EVENT_WIFI_CONNECTED,
  EVENT_WIFI_DISCONNECTED,
} EventType;

typedef struct {
  EventType type;
  bool accepted;
  uint32_t receivedAtMs;
} GameEvent;

inline const char* state_name(CheckpointState state) {
  switch (state) {
    case STATE_INACTIVE: return "INACTIVE";
    case STATE_ACTIVE: return "ACTIVE";
    case STATE_CAPTURE_PENDING: return "CAPTURE_PENDING";
    case STATE_COMPLETED: return "COMPLETED";
  }
  return "UNKNOWN";
}
