#include "wifi_manager.h"

#include <WiFi.h>
#include <time.h>
#include "config.h"
#include "game_state.h"

static void wifi_task(void*);
static bool wifi_sync_clock();

void wifi_begin() {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(TREASURE_WIFI_SSID, TREASURE_WIFI_PASSWORD);
  xTaskCreatePinnedToCore(wifi_task, "TaskWifi", 3072, nullptr, 3, nullptr, 0);
}

static void wifi_task(void*) {
  bool connectionReported = false;
  for (;;) {
    const bool connected = WiFi.status() == WL_CONNECTED;
    if (!connected) {
      if (connectionReported) {
        connectionReported = false;
        game_post_event({EVENT_WIFI_DISCONNECTED, false, millis()});
      }
      WiFi.reconnect();
    } else if (!connectionReported) {
      Serial.printf("WiFi connected: %s\n", WiFi.localIP().toString().c_str());
      if (wifi_sync_clock()) {
        connectionReported = true;
        game_post_event({EVENT_WIFI_CONNECTED, false, millis()});
      } else {
        Serial.println("NTP unavailable; retrying before MQTT TLS connection");
      }
    }
    vTaskDelay(pdMS_TO_TICKS(Config::WIFI_RETRY_INTERVAL_MS));
  }
}

static bool wifi_sync_clock() {
#if TREASURE_MQTT_USE_TLS
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");
  for (uint8_t attempt = 0; attempt < 20; attempt++) {
    if (time(nullptr) > 1700000000) return true;
    vTaskDelay(pdMS_TO_TICKS(500));
  }
  return false;
#else
  return true;
#endif
}
