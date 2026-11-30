# ESPpista — Caça ao Tesouro

Firmware Arduino/PlatformIO para cada checkpoint ESP32. A lógica roda em tarefas FreeRTOS: botão, estado do jogo, Wi-Fi, MQTT e indicadores. O servidor é a autoridade da partida; a ESP só confirma uma captura depois de receber `CAPTURE_ACK`.

## Configuração

1. Copie [include/secrets.example.h](include/secrets.example.h) para `include/secrets.h`.
2. Informe Wi-Fi, IP do broker MQTT e o `TREASURE_CHECKPOINT_ID` único de cada placa.
3. Fiação do botão em todas as pistas: D23 → botão → 3V3, com resistor de pull-down do D23 ao GND (ver [include/config.h](include/config.h)). LED no GPIO 2. Ao gravar outra placa, mude só o `TREASURE_CHECKPOINT_ID`. No boot, o serial mostra o pino usado e o nível lido.
   Se a gravação falhar com `Wrong boot mode (0x13)`, segure o botão BOOT da placa enquanto aparece `Connecting....` e solte quando a gravação começar.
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
