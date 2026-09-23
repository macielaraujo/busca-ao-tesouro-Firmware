#pragma once

#include <Arduino.h>
#include <freertos/queue.h>

typedef enum : uint8_t { OUT_CAPTURE_REQUEST, OUT_CANCEL_CAPTURE, OUT_STATUS, OUT_HEARTBEAT } OutboundType;
typedef struct { OutboundType type; uint32_t timestampMs; } OutboundMessage;

void mqtt_begin();
bool mqtt_publish_capture(uint32_t timestampMs);
void mqtt_cancel_capture();
void mqtt_publish_status();
