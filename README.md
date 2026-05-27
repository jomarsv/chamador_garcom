# Chamador de Garcom

Projeto PlatformIO para ESP32 que envia pedidos de uma mesa por MQTT e indica o status usando LEDs.

## Configuracao

1. Instale o PlatformIO.
2. Copie `include/config.example.h` para `include/config.h`.
3. Edite `include/config.h` com Wi-Fi, broker MQTT, restaurante e mesa.
4. Conecte o ESP32 ao computador.

## Comandos

```bash
pio run
pio run -t upload
pio device monitor
```

Se houver mais de uma porta serial, informe a porta manualmente:

```bash
pio run -t upload --upload-port COM10
```

## Topicos MQTT

Pedidos sao publicados em:

```text
restaurante/{RESTAURANTE_ID}/mesa/{MESA_ID}/pedido
```

Status da mesa e recebido em:

```text
restaurante/{RESTAURANTE_ID}/mesa/{MESA_ID}/status
```
