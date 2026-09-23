#include "mqtt_manager.h"

#include <ArduinoJson.h>
#include <PubSubClient.h>
#include <WiFi.h>
#include "config.h"
#if TREASURE_MQTT_USE_TLS
#include <WiFiClientSecure.h>
#include "mqtt_root_ca.h"
#endif
#include "game_state.h"

#if TREASURE_MQTT_USE_TLS
static WiFiClientSecure wifiClient;
#else
static WiFiClient wifiClient;
#endif
static PubSubClient mqttClient(wifiClient);
static QueueHandle_t outboundQueue = nullptr;
static uint32_t sequence = 0;
static uint32_t lastHeartbeatMs = 0;
static uint32_t lastConnectAttemptMs = 0;
static bool capturePending = false;
static uint32_t pendingCaptureTimestampMs = 0;
static uint32_t pendingCaptureSequence = 0;
static uint32_t lastCapturePublishMs = 0;

static void mqtt_task(void*);
static bool mqtt_connect();
static void mqtt_callback(char*, uint8_t*, unsigned int);
static void mqtt_handle_command(const uint8_t*, size_t);
static void mqtt_publish(OutboundMessage message);
static void mqtt_publish_capture_request();
static String mqtt_client_id();

void mqtt_begin() {
#if TREASURE_MQTT_USE_TLS
  wifiClient.setCACert(MQTT_ROOT_CA);
#endif
  mqttClient.setServer(TREASURE_MQTT_HOST, TREASURE_MQTT_PORT);
  mqttClient.setCallback(mqtt_callback);
  mqttClient.setBufferSize(768);
  outboundQueue = xQueueCreate(12, sizeof(OutboundMessage));
  xTaskCreatePinnedToCore(mqtt_task, "TaskMQTT", 6144, nullptr, 3, nullptr, 0);
}

bool mqtt_publish_capture(uint32_t timestampMs) {
  const OutboundMessage message = {OUT_CAPTURE_REQUEST, timestampMs};
  return outboundQueue != nullptr && xQueueSend(outboundQueue, &message, pdMS_TO_TICKS(10)) == pdTRUE;
}

void mqtt_cancel_capture() {
  if (outboundQueue == nullptr) return;
  const OutboundMessage message = {OUT_CANCEL_CAPTURE, millis()};
  xQueueSend(outboundQueue, &message, 0);
}

void mqtt_publish_status() {
  if (outboundQueue == nullptr) return;
  const OutboundMessage message = {OUT_STATUS, millis()};
  xQueueSend(outboundQueue, &message, 0);
}

static void mqtt_task(void*) {
  for (;;) {
    const bool wifiReady = xEventGroupGetBits(game_get_connectivity()) & BIT_WIFI_OK;
    if (!wifiReady) {
      if (mqttClient.connected()) mqttClient.disconnect();
      vTaskDelay(pdMS_TO_TICKS(300));
      continue;
    }
    if (!mqttClient.connected()) {
      if (millis() - lastConnectAttemptMs >= Config::MQTT_RETRY_INTERVAL_MS) {
        lastConnectAttemptMs = millis();
        mqtt_connect();
      }
      vTaskDelay(pdMS_TO_TICKS(100));
      continue;
    }
    mqttClient.loop();
    OutboundMessage message;
    while (xQueueReceive(outboundQueue, &message, 0) == pdTRUE) {
      if (message.type == OUT_CAPTURE_REQUEST) {
        if (!capturePending) {
          capturePending = true;
          pendingCaptureTimestampMs = message.timestampMs;
          pendingCaptureSequence = ++sequence;
          lastCapturePublishMs = millis();
          mqtt_publish_capture_request();
        }
      } else if (message.type == OUT_CANCEL_CAPTURE) {
        capturePending = false;
      } else {
        mqtt_publish(message);
      }
    }
    if (capturePending && millis() - lastCapturePublishMs >= Config::CAPTURE_RETRY_INTERVAL_MS) {
      lastCapturePublishMs = millis();
      mqtt_publish_capture_request();
    }
    if (millis() - lastHeartbeatMs >= Config::HEARTBEAT_INTERVAL_MS) {
      mqtt_publish({OUT_HEARTBEAT, millis()});
      lastHeartbeatMs = millis();
    }
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}

static bool mqtt_connect() {
  const String will = "{\"type\":\"OFFLINE\"}";
  const bool connected = mqttClient.connect(mqtt_client_id().c_str(), TREASURE_MQTT_USERNAME, TREASURE_MQTT_PASSWORD,
                                            Config::statusTopic().c_str(), 1, true, will.c_str());
  if (!connected) {
    Serial.printf("MQTT connect failed: %d\n", mqttClient.state());
    game_post_event({EVENT_MQTT_DOWN, false, millis()});
    return false;
  }
  mqttClient.subscribe(Config::commandTopic().c_str(), 1);
  mqttClient.publish(Config::statusTopic().c_str(), "{\"type\":\"ONLINE\"}", true);
  game_post_event({EVENT_MQTT_UP, false, millis()});
  Serial.println("MQTT connected");
  return true;
}

static void mqtt_callback(char*, uint8_t* payload, unsigned int length) { mqtt_handle_command(payload, length); }

static void mqtt_handle_command(const uint8_t* payload, size_t length) {
  StaticJsonDocument<384> doc;
  if (deserializeJson(doc, payload, length)) {
    Serial.println("Ignoring invalid MQTT command JSON");
    return;
  }
  const char* type = doc["type"] | "";
  const int checkpoint = doc["checkpointId"] | TREASURE_CHECKPOINT_ID;
  if (checkpoint != TREASURE_CHECKPOINT_ID) return;
  EventType event;
  const bool accepted = doc["accepted"] | false;
  if (!strcmp(type, "ACTIVATE")) event = EVENT_CMD_ACTIVATE;
  else if (!strcmp(type, "DEACTIVATE")) event = EVENT_CMD_DEACTIVATE;
  else if (!strcmp(type, "RESET")) event = EVENT_CMD_RESET;
  else if (!strcmp(type, "CAPTURE_ACK") || !strcmp(type, "CAPTURE_NACK")) {
    capturePending = false;
    event = EVENT_CMD_CAPTURE_ACK;
  }
  else return;
  game_post_event({event, accepted, millis()}, pdMS_TO_TICKS(10));
}

static void mqtt_publish(OutboundMessage message) {
  if (!mqttClient.connected()) return;
  StaticJsonDocument<512> doc;
  doc["gameId"] = TREASURE_GAME_ID;
  doc["checkpointId"] = TREASURE_CHECKPOINT_ID;
  doc["deviceId"] = Config::deviceId();
  doc["timestampLocalMs"] = message.timestampMs;
  String topic;
  switch (message.type) {
    case OUT_CAPTURE_REQUEST:
    case OUT_CANCEL_CAPTURE:
      return;
    case OUT_STATUS:
      doc["type"] = "STATUS";
      doc["state"] = state_name(game_get_state());
      topic = Config::statusTopic();
      break;
    case OUT_HEARTBEAT:
      doc["type"] = "HEARTBEAT";
      doc["state"] = state_name(game_get_state());
      doc["uptimeMs"] = millis();
      doc["wifiRssi"] = WiFi.RSSI();
      doc["freeHeap"] = ESP.getFreeHeap();
      doc["eventCount"] = sequence;
      topic = Config::telemetryTopic();
      break;
  }
  char output[512];
  const size_t length = serializeJson(doc, output, sizeof(output));
  mqttClient.publish(topic.c_str(), reinterpret_cast<const uint8_t*>(output), length, message.type != OUT_HEARTBEAT);
}

static void mqtt_publish_capture_request() {
  if (!mqttClient.connected() || !capturePending) return;
  StaticJsonDocument<256> doc;
  doc["type"] = "CAPTURE_REQUEST";
  doc["gameId"] = TREASURE_GAME_ID;
  doc["checkpointId"] = TREASURE_CHECKPOINT_ID;
  doc["deviceId"] = Config::deviceId();
  doc["timestampLocalMs"] = pendingCaptureTimestampMs;
  doc["seq"] = pendingCaptureSequence;
  char output[256];
  const size_t length = serializeJson(doc, output, sizeof(output));
  mqttClient.publish(Config::eventTopic().c_str(), reinterpret_cast<const uint8_t*>(output), length, false);
}

static String mqtt_client_id() {
  return "treasure-" + Config::deviceId() + "-" + String((uint32_t)ESP.getEfuseMac(), HEX);
}
