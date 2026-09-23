# ESPpista — Caça ao Tesouro

Firmware Arduino/PlatformIO para cada checkpoint ESP32. A lógica roda em tarefas FreeRTOS: botão, estado do jogo, Wi-Fi, MQTT e indicadores. O servidor é a autoridade da partida; a ESP só confirma uma captura depois de receber `CAPTURE_ACK`.

## Configuração

1. Copie [include/secrets.example.h](include/secrets.example.h) para `include/secrets.h`.
2. Informe Wi-Fi, IP do broker MQTT e o `TREASURE_CHECKPOINT_ID` único de cada placa.
3. Ajuste os pinos no [include/config.h](include/config.h) conforme sua montagem. O padrão é botão no GPIO 27 para GND e LED no GPIO 2.
4. Execute `pio run -t upload` e acompanhe com `pio device monitor`.

`secrets.h` é ignorado pelo Git. Não use o mesmo checkpoint ID em duas placas.

Para HiveMQ Cloud, use o hostname do cluster, porta `8883` e `TREASURE_MQTT_USE_TLS 1`. O firmware valida o certificado TLS com a raiz pública Let's Encrypt e sincroniza o relógio por NTP antes de conectar.

## Protocolo

Tópicos por checkpoint:

- `treasure/game/{gameId}/checkpoint/{checkpointId}/event`
- `treasure/game/{gameId}/checkpoint/{checkpointId}/cmd`
- `treasure/game/{gameId}/checkpoint/{checkpointId}/status`
- `treasure/game/{gameId}/checkpoint/{checkpointId}/telemetry`

Capturas usam QoS 1 e `seq`; o servidor deduplica por `deviceId:seq`. O BLE anuncia o ID da pista, estado local e versão do protocolo em manufacturer data (`TR`, versão, checkpoint uint16 LE, estado).
