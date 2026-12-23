// IoT Message Display
// Receives a message over the internet (MQTT) and shows it on an OLED screen.
#include <WiFi.h>
#include <Wire.h>
#include <Preferences.h>
#include <mbedtls/md.h>
#include <PubSubClient.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "config.h"
#include "message.h"

Adafruit_SSD1306 oled(128, 64, &Wire, -1);
WiFiClient network;
PubSubClient mqtt(network);
Preferences memory;   // keeps its values when the power is off

const String BASE = String("message-display/") + DISPLAY_ID;
const String TOPIC_MESSAGE = BASE + "/message";  // web page -> display
const String TOPIC_SHOWN   = BASE + "/shown";    // display -> web page
const String TOPIC_STATUS  = BASE + "/status";   // online / offline

bool hasMessage = false;
unsigned long lastTry = 0;
uint64_t lastTime = 0;  // time of the newest accepted message

void showText(const std::string& text) {
  // Large letters: 10 per line, 4 lines. If it doesn't fit, use small letters.
  int size = 2;
  auto lines = wrapText(text, 10);
  if (lines.size() > 4) {
    size = 1;
    lines = wrapText(text, 21);
  }
  int lineHeight = 8 * size;
  int y = (64 - (int)lines.size() * lineHeight) / 2;
  oled.clearDisplay();
  oled.setTextSize(size);
  oled.setTextColor(SSD1306_WHITE);
  for (auto& line : lines) {
    int x = (128 - (int)line.size() * 6 * size) / 2;
    oled.setCursor(x < 0 ? 0 : x, y);
    oled.print(line.c_str());
    y += lineHeight;
  }
  oled.display();
}

// SHA-256 hash, returned as 32 raw bytes.
std::string sha256(const std::string& data) {
  unsigned char hash[32];
  mbedtls_md(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256),
             (const unsigned char*)data.data(), data.size(), hash);
  return std::string((const char*)hash, 32);
}

// Signs "displayId|time|text" with the secret code (HMAC-SHA256, RFC 2104).
// Written out here because ESP32 core 4.0 removed the ready-made function.
std::string sign(const std::string& signedPart) {
  std::string key = SECRET_CODE;
  if (key.size() > 64) key = sha256(key);
  key.resize(64, '\0');
  std::string inner = key, outer = key;
  for (int i = 0; i < 64; i++) {
    inner[i] ^= 0x36;
    outer[i] ^= 0x5c;
  }
  std::string hash = sha256(outer + sha256(inner + DISPLAY_ID + "|" + signedPart));

  std::string hex;
  char two[3];
  for (unsigned char c : hash) {
    snprintf(two, sizeof(two), "%02x", c);
    hex += two;
  }
  return hex;
}

// Runs each time a message arrives.
void onMessage(char* topic, byte* data, unsigned int length) {
  Message m = parseMessage(std::string((char*)data, length));
  if (!m.ok) {
    Serial.println("Ignored: wrong format");
    return;
  }
  if (!sameSignature(m.signature, sign(m.signedPart))) {
    Serial.println("Ignored: wrong secret code");
    return;
  }
  // Older messages are refused, so nobody can record one and send it again.
  uint64_t time = strtoull(m.time.c_str(), nullptr, 10);
  if (time < lastTime) {
    Serial.println("Ignored: old message");
    return;
  }
  if (time > lastTime) {
    lastTime = time;
    memory.putULong64("lastTime", lastTime);
  }
  hasMessage = true;
  showText(m.text);
  Serial.printf("Showing: %s\n", m.text.c_str());
  mqtt.publish(TOPIC_SHOWN.c_str(), m.time.c_str());
}

void connectMqtt() {
  String clientId = "display-" + String((uint32_t)esp_random(), HEX);
  // If the display drops off, the broker announces "offline" for us.
  bool ok = mqtt.connect(clientId.c_str(), TOPIC_STATUS.c_str(), 0, true, "offline");
  if (!ok) {
    Serial.printf("MQTT failed, code %d\n", mqtt.state());
    return;
  }
  Serial.println("Connected");
  mqtt.publish(TOPIC_STATUS.c_str(), "online", true);
  if (!hasMessage) showText("Ready");
  mqtt.subscribe(TOPIC_MESSAGE.c_str());
}

void setup() {
  Serial.begin(115200);
  memory.begin("display");
  lastTime = memory.getULong64("lastTime", 0);
  Wire.begin(PIN_SDA, PIN_SCL);
  if (!oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS))
    Serial.println("OLED not found, check the wiring");
  showText("Connecting");
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_NAME, WIFI_PASSWORD);
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(onMessage);
}

void loop() {
  if (mqtt.connected()) {
    mqtt.loop();
  } else if (WiFi.status() == WL_CONNECTED && (lastTry == 0 || millis() - lastTry > 5000)) {
    lastTry = millis();
    connectMqtt();
  }
  delay(10);
}
