#pragma once

// Copie este arquivo para secrets.h e preencha os dados do Wi-Fi e do broker.
// EMQX Cloud: host do deployment, porta 8883, TLS 1.
// Mosquitto em LAN: IP do PC, porta 1883, TLS 0.
// Nunca versione secrets.h.
#define TREASURE_WIFI_SSID "SUA_REDE"
#define TREASURE_WIFI_PASSWORD "SUA_SENHA"
#define TREASURE_MQTT_HOST "SEU_DEPLOYMENT.emqxsl.com"
#define TREASURE_MQTT_PORT 8883
#define TREASURE_MQTT_USERNAME ""
#define TREASURE_MQTT_PASSWORD ""
#define TREASURE_MQTT_USE_TLS 1

// Cada placa deve ter um checkpoint diferente (1, 2, 3...).
// Pino e polaridade do botao de cada pista ficam em include/config.h.
#define TREASURE_CHECKPOINT_ID 1
#define TREASURE_GAME_ID "game-001"
