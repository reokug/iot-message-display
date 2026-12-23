// Copy this file, name the copy config.h, and fill in your values.
// config.h is never uploaded to GitHub, so your password and code stay private.
#pragma once

// Wi-Fi. These values work in the free Wokwi simulator.
#define WIFI_NAME     "Wokwi-GUEST"
#define WIFI_PASSWORD ""

// Copy these two from the Settings part of the web page.
#define DISPLAY_ID  "paste-display-id-here"
#define SECRET_CODE "paste-secret-code-here"

// Free public MQTT broker (the service that passes messages along).
#define MQTT_HOST "broker.hivemq.com"
#define MQTT_PORT 1883

// OLED wiring
#define PIN_SDA 21
#define PIN_SCL 22
#define OLED_ADDRESS 0x3C
