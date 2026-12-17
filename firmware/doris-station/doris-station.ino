#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <WiFiMulti.h>
#include <esp_task_wdt.h>

#include "config.h"
#include "doris_logic.h"

#if ENABLE_DFPLAYER
#include <DFRobotDFPlayerMini.h>
#endif

using namespace doris;

// =============================================================================
// ĐỐI TƯỢNG PHẦN CỨNG & TRẠNG THÁI TOÀN CỤC
// =============================================================================
#if LED_TYPE_SK6812_RGBW
Adafruit_NeoPixel strip(LED_COUNT, PIN_LED_DATA, NEO_GRBW + NEO_KHZ800);
#else
Adafruit_NeoPixel strip(LED_COUNT, PIN_LED_DATA, NEO_GRB + NEO_KHZ800);
#endif

WiFiMulti wifiMulti;
Preferences prefs;

#if ENABLE_DFPLAYER
HardwareSerial dfSerial(1);
DFRobotDFPlayerMini dfPlayer;
bool dfReady = false;
#endif

EnvironmentData currentEnv;
VirtualSensorData currentVirtual;
DorisAiWeights aiWeights;
StationOutput lastOutput;

bool testMode = DEFAULT_TEST_MODE;
bool mopActive = false;
uint32_t mopExpireMs = 0;
bool muted = false;
uint8_t ledBrightness = 180;
uint8_t dfVolume = 24;

uint32_t lastPollMs = 0;
uint32_t lastTelemetryMs = 0;
uint32_t lastLedMs = 0;
uint32_t lastBuzzerMs = 0;
uint32_t lastVirtualTickMs = 0;
uint32_t virtualWetAccumMs = 0;
uint32_t lastApiWetDurationSec = 0;
uint32_t lampDockedSinceMs = 0;
bool prevLampDocked = true;

uint8_t prevAlertLevel = 255;
bool prevPowerOutage = false;
bool prevMuted = false;
uint32_t lastLevel3AudioMs = 0;

// Trạng thái 3 nút bấm (chống dội + phân biệt nhấn ngắn/giữ)
struct ButtonState {
  int pin;
  bool lastRaw = HIGH;
  bool stable = HIGH;
  uint32_t lastChangeMs = 0;
  uint32_t pressedAtMs = 0;
  bool longHandled = false;
};

ButtonState btnMute{PIN_BTN_MUTE};
ButtonState btnMop{PIN_BTN_MOP};
ButtonState btnTest{PIN_BTN_TEST};

// =============================================================================
// NVS PERSISTENCE (LƯU TRỌNG SỐ AI & CẤU HÌNH)
// =============================================================================
void loadNvs() {
  prefs.begin("doris", true);
  aiWeights.w0 = prefs.getFloat("w0", -2.3f);
  aiWeights.w1 = prefs.getFloat("w1", 2.1f);
  aiWeights.w2 = prefs.getFloat("w2", 1.6f);
  aiWeights.w3 = prefs.getFloat("w3", 2.4f);
  aiWeights.w4 = prefs.getFloat("w4", 0.65f);
  ledBrightness = prefs.getUChar("bright", 180);
  dfVolume = prefs.getUChar("vol", 24);
  prefs.end();
}

void saveAiWeights() {
  prefs.begin("doris", false);
  prefs.putFloat("w0", aiWeights.w0);
  prefs.putFloat("w1", aiWeights.w1);
  prefs.putFloat("w2", aiWeights.w2);
  prefs.putFloat("w3", aiWeights.w3);
  prefs.putFloat("w4", aiWeights.w4);
  prefs.end();
}

// =============================================================================
// ÂM THANH (DFPLAYER + PIEZO KHÔNG CHẶN)
// =============================================================================
void playVoiceTrack(uint8_t trackNum) {
#if ENABLE_DFPLAYER
  if (!dfReady) return;
  dfPlayer.playMp3Folder(trackNum);
#else
  (void)trackNum;
#endif
}

void updateAudio(const StationOutput& out, uint32_t now_ms) {
  const bool levelChanged = (out.alert_level != prevAlertLevel);
  const bool powerChanged = (out.power_outage && !prevPowerOutage);
  const bool justMuted = (out.muted && !prevMuted);

  if (justMuted) {
#if ENABLE_DFPLAYER
    if (dfReady) dfPlayer.stop();
#endif
  }

  if (powerChanged && !out.muted) {
    playVoiceTrack(4);  // 0004.mp3: "Mất điện..." + checklist
  } else if (levelChanged) {
    if (out.alert_level == 1 && !out.muted) playVoiceTrack(1);
    if (out.alert_level == 2 && !out.muted) playVoiceTrack(2);
    if (out.alert_level == 3 && !out.muted) {
      playVoiceTrack(3);
      lastLevel3AudioMs = now_ms;
    }
  } else if (out.alert_level == 3 && !out.muted && (now_ms - lastLevel3AudioMs > 12000UL)) {
    playVoiceTrack(3);
    lastLevel3AudioMs = now_ms;
  }

#if ENABLE_PIEZO
#if PIEZO_ACTIVE_LOW
  if (out.alert_level == 3 && !out.muted) {
    // Còi hú ngắt quãng nhanh ở Mức 3 (tắt được bằng nút tắt tiếng)
    const bool beepOn = ((now_ms / 260UL) % 2) == 0;
    digitalWrite(PIN_PIEZO, beepOn ? LOW : HIGH);
  } else if (out.alert_level == 2 && !out.muted) {
    // Bíp ngắn 150ms mỗi 2.5 giây ở Mức 2
    const bool beepOn = (now_ms % 2500UL) < 150UL;
    digitalWrite(PIN_PIEZO, beepOn ? LOW : HIGH);
  } else {
    digitalWrite(PIN_PIEZO, HIGH);  // Tắt còi (Active-LOW)
  }
#else
  static bool buzzerActive = false;
  if (out.alert_level == 3 && !out.muted) {
    // Còi hú 2 tông liên tục ở Mức 3 (tắt được bằng nút tắt tiếng)
    if (now_ms - lastBuzzerMs >= 260UL) {
      lastBuzzerMs = now_ms;
      static bool highTone = false;
      highTone = !highTone;
      tone(PIN_PIEZO, highTone ? 2400 : 1700, 240);
      buzzerActive = true;
    }
  } else if (out.alert_level == 2 && !out.muted) {
    // Bíp ngắn mỗi 2.5 giây ở Mức 2
    if (now_ms - lastBuzzerMs >= 2500UL) {
      lastBuzzerMs = now_ms;
      tone(PIN_PIEZO, 1900, 120);
      buzzerActive = true;
    }
  } else {
    if (buzzerActive) {
      noTone(PIN_PIEZO);
      buzzerActive = false;
    }
    pinMode(PIN_PIEZO, OUTPUT);
    digitalWrite(PIN_PIEZO, LOW);
  }
#endif
#endif

  prevAlertLevel = out.alert_level;
  prevPowerOutage = out.power_outage;
  prevMuted = out.muted;
}

// =============================================================================
// HIỆU ỨNG LED SK6812 / WS2812B
// =============================================================================
uint32_t makeColor(uint8_t r, uint8_t g, uint8_t b, uint8_t w = 0) {
#if LED_TYPE_SK6812_RGBW
  return strip.Color(r, g, b, w);
#else
  (void)w;
  return strip.Color(r, g, b);
#endif
}

void updateLeds(const StationOutput& out, uint32_t now_ms) {
  if (now_ms - lastLedMs < 40UL) return;
  lastLedMs = now_ms;

  strip.setBrightness(ledBrightness);

  if (out.alert_level == 3) {
    // Đỏ nháy khẩn cấp
    const bool on = ((now_ms / 180UL) % 2) == 0;
    const uint32_t c = on ? makeColor(255, 20, 20, 0) : makeColor(40, 0, 0, 0);
    for (int i = 0; i < LED_COUNT; ++i) strip.setPixelColor(i, c);
  } else if (out.alert_level == 2) {
    // Cam dâng theo cột tỉ lệ thời gian ướt (30s -> 600s)
    int lit = 4 + static_cast<int>((min<uint32_t>(out.wet_duration_s, 600) * (LED_COUNT - 4)) / 600);
    for (int i = 0; i < LED_COUNT; ++i) {
      strip.setPixelColor(i, i < lit ? makeColor(255, 110, 10, 0) : makeColor(20, 8, 0, 0));
    }
  } else if (out.alert_level == 1) {
    // Xanh dương gợn sóng nhịp thở
    const float phase = (now_ms % 2600UL) / 2600.0f * 2.0f * PI;
    const uint8_t b = static_cast<uint8_t>(110 + 130 * (0.5f + 0.5f * sinf(phase)));
    const uint8_t g = static_cast<uint8_t>(b * 0.45f);
    for (int i = 0; i < LED_COUNT; ++i) strip.setPixelColor(i, makeColor(0, g, b, 0));
  } else {
    // Mức 0: Vàng ấm 2700-3000K
    const uint32_t warm = makeColor(255, 165, 55, 190);
    for (int i = 0; i < LED_COUNT; ++i) strip.setPixelColor(i, warm);
  }

  strip.show();
#if ENABLE_VBUS_CTRL
  if (PIN_VBUS_CTRL >= 0) {
    // AO3401 P-MOSFET thường dẫn khi kéo LOW (nếu dùng module NPN đảo thì đổi lại)
    digitalWrite(PIN_VBUS_CTRL, out.vbus_enable ? LOW : HIGH);
  }
#endif
}

// =============================================================================
// XỬ LÝ LỆNH TỪ WEB / NÚT BẤM / SERIAL
// =============================================================================
void applyCommand(const char* action, int duration_min, int brightness, int volume) {
  if (strcmp(action, "mute") == 0) {
    muted = true;
  } else if (strcmp(action, "unmute") == 0) {
    muted = false;
  } else if (strcmp(action, "mop_mode") == 0) {
    if (duration_min <= 0) {
      mopActive = false;
    } else {
      mopActive = true;
      mopExpireMs = millis() + static_cast<uint32_t>(duration_min) * 60000UL;
    }
  } else if (strcmp(action, "false_alarm") == 0) {
    muted = true;
    if (onlineSgdUpdate(aiWeights, currentEnv, 0.0f, testMode)) {
      saveAiWeights();
    }
  } else if (strcmp(action, "test") == 0) {
    testMode = !testMode;
    virtualWetAccumMs = 0;
  } else if (strcmp(action, "reset_ai") == 0) {
    aiWeights = resetAiWeights();
    saveAiWeights();
  } else if (strcmp(action, "set_config") == 0) {
    if (brightness >= 10 && brightness <= 255) {
      ledBrightness = static_cast<uint8_t>(brightness);
    }
    if (volume >= 0 && volume <= 30) {
      dfVolume = static_cast<uint8_t>(volume);
#if ENABLE_DFPLAYER
      if (dfReady) dfPlayer.volume(dfVolume);
#endif
    }
    prefs.begin("doris", false);
    prefs.putUChar("bright", ledBrightness);
    prefs.putUChar("vol", dfVolume);
    prefs.end();
  }
}

void pollButton(ButtonState& b, uint32_t now_ms, void (*onShort)(), void (*onLong)()) {
  const bool raw = digitalRead(b.pin);
  if (raw != b.lastRaw) {
    b.lastChangeMs = now_ms;
    b.lastRaw = raw;
  }
  if ((now_ms - b.lastChangeMs) > 40UL && raw != b.stable) {
    b.stable = raw;
    if (b.stable == LOW) {
      b.pressedAtMs = now_ms;
      b.longHandled = false;
    } else if (!b.longHandled && onShort) {
      onShort();
    }
  }
  if (b.stable == LOW && !b.longHandled && onLong && (now_ms - b.pressedAtMs) >= 1500UL) {
    b.longHandled = true;
    onLong();
  }
}

// =============================================================================
// HTTP/HTTPS POLLING TỚI NEXT.JS API
// =============================================================================
bool beginHttp(HTTPClient& http, WiFiClient& plainClient, WiFiClientSecure& tlsClient, const String& path) {
  String url = String(API_BASE_URL) + path;
  if (url.startsWith("https://")) {
    tlsClient.setInsecure();
    return http.begin(tlsClient, url);
  }
  return http.begin(plainClient, url);
}

void syncWithApi(uint32_t now_ms, const StationOutput& currentOut, bool forceTelemetry) {
  if (WiFi.status() != WL_CONNECTED) return;

  WiFiClient plainClient;
  WiFiClientSecure tlsClient;

  // 1. GET /api/device/env
  if (now_ms - lastPollMs >= POLL_INTERVAL_MS) {
    lastPollMs = now_ms;
    HTTPClient http;
    http.setTimeout(3000);
    if (beginHttp(http, plainClient, tlsClient, "/api/device/env")) {
      if (strlen(DEVICE_TOKEN) > 0) http.addHeader("x-device-token", DEVICE_TOKEN);
      int code = http.GET();
      static int lastEnvHttpCode = 0;
      if (code != lastEnvHttpCode) {
        lastEnvHttpCode = code;
        Serial.printf("[API] GET /api/device/env -> %d\n", code);
      }
      if (code == 200) {
        JsonDocument doc;
        DeserializationError err = deserializeJson(doc, http.getString());
        if (!err) {
          JsonObject env = doc["environment"];
          currentEnv.rain_mm_h = env["rain_mm_h"] | 0.0f;
          currentEnv.rain_forecast_6h_mm = env["rain_forecast_6h_mm"] | 0.0f;
          currentEnv.tide_m = env["tide_m"] | 1.15f;
          const char* trend = env["tide_trend"] | "falling";
          currentEnv.tide_rising = (strcmp(trend, "rising") == 0);

          JsonObject vs = doc["virtual_sensor"];
          const bool apiWet = vs["sensor_wet"] | false;
          const uint32_t apiWetDur = vs["wet_duration_s"] | 0;
          if (!apiWet || apiWetDur != lastApiWetDurationSec) {
            lastApiWetDurationSec = apiWetDur;
            virtualWetAccumMs = apiWet ? (apiWetDur * 1000UL) : 0UL;
          }
          currentVirtual.sensor_wet = apiWet;
          currentVirtual.wet_duration_s = apiWetDur;
          currentVirtual.power_loss = vs["power_loss"] | false;
          currentVirtual.time_scale = vs["time_scale"] | 10;

          JsonArray cmds = doc["pending_commands"].as<JsonArray>();
          for (JsonObject cmd : cmds) {
            const char* action = cmd["action"] | "";
            int dur = cmd["duration_min"] | 15;
            int bri = cmd["brightness"] | -1;
            int vol = cmd["volume"] | -1;
            applyCommand(action, dur, bri, vol);
          }
        }
      }
      http.end();
    }
  }

  // 2. POST /api/device/telemetry
  if (forceTelemetry || (now_ms - lastTelemetryMs >= TELEMETRY_HEARTBEAT_MS)) {
    lastTelemetryMs = now_ms;
    HTTPClient http;
    http.setTimeout(3000);
    if (beginHttp(http, plainClient, tlsClient, "/api/device/telemetry")) {
      http.addHeader("Content-Type", "application/json");
      if (strlen(DEVICE_TOKEN) > 0) http.addHeader("x-device-token", DEVICE_TOKEN);

      JsonDocument doc;
      doc["device_id"] = DEVICE_ID;
      doc["alert_level"] = currentOut.alert_level;
      doc["ai_flood_prob"] = currentOut.ai_flood_prob;
      doc["test_mode"] = currentOut.test_mode;
      doc["power_outage"] = currentOut.power_outage;
      doc["mop_active"] = currentOut.mop_active;
      doc["muted"] = currentOut.muted;
      doc["lamp_docked"] = currentOut.lamp_docked;
      doc["battery_pct"] = currentOut.battery_pct;
      doc["real_sensor_wet"] = currentOut.real_sensor_wet;
      doc["uptime_s"] = currentOut.uptime_s;
      doc["reason"] = currentOut.reason;
      doc["source"] = "hardware";

      String body;
      serializeJson(doc, body);
      http.POST(body);
      http.end();
    }
  }
}

// =============================================================================
// SETUP & LOOP
// =============================================================================
void setup() {
#if ENABLE_PIEZO
  pinMode(PIN_PIEZO, OUTPUT);
#if PIEZO_ACTIVE_LOW
  digitalWrite(PIN_PIEZO, HIGH);
#else
  digitalWrite(PIN_PIEZO, LOW);
#endif
#endif
  Serial.begin(115200);
  delay(1500);
  Serial.println("\n=== DORIS STATION KHOI DONG ===");

  pinMode(PIN_STATUS_LED, OUTPUT);
  pinMode(PIN_BTN_MUTE, INPUT_PULLUP);
#if MUTE_USE_TOGGLE_SWITCH
  delay(10);
  btnMute.lastRaw = digitalRead(PIN_BTN_MUTE);
  btnMute.stable = btnMute.lastRaw;
  muted = (btnMute.stable == LOW);
  Serial.printf("[Mute Switch] Trang thai ban dau: %s\n", muted ? "TAT TIENG" : "BAT TIENG");
#endif
  pinMode(PIN_BTN_MOP, INPUT_PULLUP);
  pinMode(PIN_BTN_TEST, INPUT_PULLUP);
#if ENABLE_HALL_SENSOR
  pinMode(PIN_HALL_SENSOR, INPUT_PULLUP);
#endif
#if ENABLE_VBUS_CTRL
  if (PIN_VBUS_CTRL >= 0) {
    pinMode(PIN_VBUS_CTRL, OUTPUT);
    digitalWrite(PIN_VBUS_CTRL, HIGH);
  }
#endif

  strip.begin();
  strip.show();

  loadNvs();

#if ENABLE_DFPLAYER
  dfSerial.begin(9600, SERIAL_8N1, PIN_DF_RX, PIN_DF_TX);
  if (dfPlayer.begin(dfSerial, false, true)) {
    dfReady = true;
    dfPlayer.volume(dfVolume);
    Serial.println("[DFPlayer] San sang");
  } else {
    Serial.println("[DFPlayer] Chua ket noi (bo qua am thanh giong noi)");
  }
#endif

  WiFi.mode(WIFI_STA);
#if BOARD_ESP32_C3_SUPERMINI
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
#endif
  if (strlen(WIFI_SSID_1) > 0 && strcmp(WIFI_SSID_1, "YOUR_WIFI_SSID") != 0) {
    wifiMulti.addAP(WIFI_SSID_1, WIFI_PASS_1);
  }
  if (strlen(WIFI_SSID_2) > 0) wifiMulti.addAP(WIFI_SSID_2, WIFI_PASS_2);
  if (strlen(WIFI_SSID_3) > 0) wifiMulti.addAP(WIFI_SSID_3, WIFI_PASS_3);

  Serial.print("[WiFi] Dang ket noi...");
  uint32_t startWait = millis();
  while (wifiMulti.run() != WL_CONNECTED && millis() - startWait < 12000UL) {
    delay(250);
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("OK (%s -> %s)\n", WiFi.SSID().c_str(), WiFi.localIP().toString().c_str());
  } else {
    Serial.printf("Offline mode (status=%d)\n", static_cast<int>(WiFi.status()));
  }
  Serial.print("[Station MAC] ");
  Serial.println(WiFi.macAddress());

#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
  esp_task_wdt_config_t wdtCfg = {.timeout_ms = 15000, .idle_core_mask = 0, .trigger_panic = true};
  if (esp_task_wdt_reconfigure(&wdtCfg) == ESP_ERR_INVALID_STATE) {
    esp_task_wdt_init(&wdtCfg);
  }
  esp_task_wdt_add(NULL);
#else
  esp_task_wdt_init(15, true);
  esp_task_wdt_add(NULL);
#endif
}

void loop() {
  esp_task_wdt_reset();
  const uint32_t now_ms = millis();

  if (WiFi.status() != WL_CONNECTED) {
    static uint32_t lastReconnect = 0;
    if (now_ms - lastReconnect > 10000UL) {
      lastReconnect = now_ms;
      if (wifiMulti.run() == WL_CONNECTED) {
        Serial.printf("[WiFi] Da ket noi: %s (IP: %s)\n", WiFi.SSID().c_str(),
                      WiFi.localIP().toString().c_str());
      }
    }
  }

  if (mopActive && now_ms >= mopExpireMs) mopActive = false;

  // Đọc 3 nút vật lý
#if MUTE_USE_TOGGLE_SWITCH
  {
    const bool rawMute = digitalRead(PIN_BTN_MUTE);
    if (rawMute != btnMute.lastRaw) {
      btnMute.lastChangeMs = now_ms;
      btnMute.lastRaw = rawMute;
    }
    if ((now_ms - btnMute.lastChangeMs) > 40UL && rawMute != btnMute.stable) {
      btnMute.stable = rawMute;
      muted = (btnMute.stable == LOW);
      Serial.printf("[Mute Switch] %s\n", muted ? "TAT TIENG" : "BAT TIENG");
    }
  }
#else
  pollButton(
      btnMute, now_ms, []() { muted = !muted; },
      []() { applyCommand("false_alarm", 0, -1, -1); });
#endif
  pollButton(
      btnMop, now_ms, []() { applyCommand("mop_mode", mopActive ? 0 : 15, -1, -1); }, nullptr);
  pollButton(
      btnTest, now_ms, []() { applyCommand("test", 0, -1, -1); },
      []() { applyCommand("reset_ai", 0, -1, -1); });

  // Lệnh nhanh qua Serial Monitor
  if (Serial.available()) {
    char c = static_cast<char>(Serial.read());
    if (c == 't') applyCommand("test", 0, -1, -1);
    if (c == 'm') applyCommand("mop_mode", mopActive ? 0 : 15, -1, -1);
    if (c == 'u') muted = !muted;
    if (c == 'f') applyCommand("false_alarm", 0, -1, -1);
    if (c == 'r') applyCommand("reset_ai", 0, -1, -1);
    if (c == 's') {
      Serial.printf("Lvl=%d AI=%.2f Test=%d Outage=%d Muted=%d Reason=%s\n",
                    lastOutput.alert_level, lastOutput.ai_flood_prob,
                    lastOutput.test_mode,
                    lastOutput.power_outage, lastOutput.muted, lastOutput.reason);
    }
  }

  // Station dùng nguồn 5V trực tiếp (mất điện chỉ giả lập qua virtual_sensor trong Test Mode)
  const bool realPowerOutage = false;

  bool lampDocked = true;
#if ENABLE_HALL_SENSOR
  lampDocked = (digitalRead(PIN_HALL_SENSOR) == LOW);
#endif
  if (lampDocked && !prevLampDocked) lampDockedSinceMs = now_ms;
  prevLampDocked = lampDocked;

  const uint8_t batPct = 100;

  // Tính thời gian ướt khi bật Test Mode + time_scale
  if (testMode && currentVirtual.sensor_wet) {
    if (lastVirtualTickMs > 0) {
      virtualWetAccumMs += (now_ms - lastVirtualTickMs) * max<uint16_t>(1, currentVirtual.time_scale);
    }
    lastVirtualTickMs = now_ms;
  } else {
    lastVirtualTickMs = now_ms;
    virtualWetAccumMs = 0;
  }

  VirtualSensorData effectiveVs = currentVirtual;
  effectiveVs.wet_duration_s = max<uint32_t>(currentVirtual.wet_duration_s, virtualWetAccumMs / 1000UL);

  StationInput in;
  in.env = currentEnv;
  in.virtual_sensor = effectiveVs;
  in.weights = aiWeights;
  in.test_mode = testMode;
  in.real_sensor_wet = false;
  in.real_wet_duration_s = 0;
  in.real_power_outage = realPowerOutage;
  in.mop_active = mopActive;
  in.muted = muted;
  in.lamp_docked = lampDocked;
  in.lamp_docked_duration_ms = lampDocked ? (now_ms - lampDockedSinceMs) : 0;
  in.battery_pct = batPct;
  in.uptime_s = now_ms / 1000UL;

  const uint8_t oldLvl = lastOutput.alert_level;
  lastOutput = evaluateDorisState(in);

  updateLeds(lastOutput, now_ms);
  updateAudio(lastOutput, now_ms);
  syncWithApi(now_ms, lastOutput, lastOutput.alert_level != oldLvl);
  delay(10);
}
