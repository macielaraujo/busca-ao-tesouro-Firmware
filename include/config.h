#pragma once

#include <Arduino.h>
#if __has_include("secrets.h")
#include "secrets.h"
#else
// Mantém a compilação verificável sem expor uma rede real. Copie
// secrets.example.h para secrets.h antes de gravar uma placa.
#warning "secrets.h ausente: use include/secrets.example.h como modelo"
#define TREASURE_WIFI_SSID "CONFIGURE_ME"
#define TREASURE_WIFI_PASSWORD "CONFIGURE_ME"
#define TREASURE_MQTT_HOST "0.0.0.0"
#define TREASURE_MQTT_PORT 1883
#define TREASURE_MQTT_USERNAME ""
#define TREASURE_MQTT_PASSWORD ""
#define TREASURE_MQTT_USE_TLS 1
#define TREASURE_CHECKPOINT_ID 1
#define TREASURE_GAME_ID "game-001"
#endif

// Fiação padrão do botão em todas as pistas: D23 -> botão -> 3V3, com resistor de
// pull-down do D23 para o GND (o pull-down interno também fica ligado).
// ACTIVE_LOW 0: pressionar leva o GPIO a 3V3. ACTIVE_LOW 1: pressionar leva o GPIO ao GND.
// Para uma placa montada diferente, defina TREASURE_BUTTON_PIN/TREASURE_BUTTON_ACTIVE_LOW no secrets.h.
#ifndef TREASURE_BUTTON_PIN
#define TREASURE_BUTTON_PIN 23
#endif
#ifndef TREASURE_BUTTON_ACTIVE_LOW
#define TREASURE_BUTTON_ACTIVE_LOW 0
#endif

namespace Config {
constexpr uint8_t BUTTON_PIN = TREASURE_BUTTON_PIN;
constexpr uint8_t LED_PIN = 2;
constexpr int8_t BUZZER_PIN = -1;  // Defina um GPIO válido para habilitar.
constexpr bool BUTTON_ACTIVE_LOW = TREASURE_BUTTON_ACTIVE_LOW;
constexpr uint32_t BUTTON_DEBOUNCE_MS = 40;
constexpr uint32_t HEARTBEAT_INTERVAL_MS = 5000;
constexpr uint32_t WIFI_RETRY_INTERVAL_MS = 5000;
constexpr uint32_t MQTT_RETRY_INTERVAL_MS = 3000;
constexpr uint32_t CAPTURE_ACK_TIMEOUT_MS = 8000;
constexpr uint32_t CAPTURE_RETRY_INTERVAL_MS = 1500;
constexpr uint16_t PROTOCOL_VERSION = 1;
constexpr char BLE_SERVICE_UUID[] = "a0c0f001-9c8e-4c20-a4d7-4d0c6a2b0001";
constexpr char BLE_NAME_PREFIX[] = "Treasure-CP-";

inline String checkpointId() { return String(TREASURE_CHECKPOINT_ID); }
inline String deviceId() { return "cp-" + String(TREASURE_CHECKPOINT_ID); }
inline String commandTopic() {
  return "treasure/game/" + String(TREASURE_GAME_ID) + "/checkpoint/" + checkpointId() + "/cmd";
}
inline String eventTopic() {
  return "treasure/game/" + String(TREASURE_GAME_ID) + "/checkpoint/" + checkpointId() + "/event";
}
inline String statusTopic() {
  return "treasure/game/" + String(TREASURE_GAME_ID) + "/checkpoint/" + checkpointId() + "/status";
}
inline String telemetryTopic() {
  return "treasure/game/" + String(TREASURE_GAME_ID) + "/checkpoint/" + checkpointId() + "/telemetry";
}
}  // namespace Config
