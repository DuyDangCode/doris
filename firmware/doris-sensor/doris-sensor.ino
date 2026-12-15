#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

#include "config.h"
#include "sensor_logic.h"

using namespace doris_sensor;

uint8_t stationMac[6] = STATION_MAC;
RTC_DATA_ATTR uint32_t seqCounter = 0;
RTC_DATA_ATTR uint8_t lastChannel = 1;

WetVoter voter;
bool lastSentWet = false;
uint32_t lastSampleMs = 0;
uint32_t lastSendMs = 0;
volatile bool ackReceived = false;
volatile bool ackSuccess = false;

bool isBroadcastMac(const uint8_t* mac) {
  for (int i = 0; i < 6; ++i) {
    if (mac[i] != 0xFF) return false;
  }
  return true;
}

#if defined(ESP_IDF_VERSION) && ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 5, 0)
void onEspNowSent(const wifi_tx_info_t* info, esp_now_send_status_t status) {
  (void)info;
#else
void onEspNowSent(const uint8_t* mac, esp_now_send_status_t status) {
  (void)mac;
#endif
  ackSuccess = (status == ESP_NOW_SEND_SUCCESS);
  ackReceived = true;
}

void readElectrodes(uint16_t& adc_fwd, uint16_t& adc_rev) {
  // Pha 1: Cấp xung thuận
  pinMode(PIN_PROBE_EXCITE, OUTPUT);
  pinMode(PIN_PROBE_B, OUTPUT);
  digitalWrite(PIN_PROBE_EXCITE, HIGH);
  digitalWrite(PIN_PROBE_B, LOW);
  delayMicroseconds(2000);
  adc_fwd = static_cast<uint16_t>(analogRead(PIN_PROBE_ADC));

  // Pha 2: Đảo cực chống điện phân điện cực Inox
  digitalWrite(PIN_PROBE_EXCITE, LOW);
  digitalWrite(PIN_PROBE_B, HIGH);
  delayMicroseconds(2000);
  adc_rev = static_cast<uint16_t>(analogRead(PIN_PROBE_ADC));

  // Trả về High-Z để tiết kiệm pin và không gây điện phân
  pinMode(PIN_PROBE_EXCITE, INPUT);
  pinMode(PIN_PROBE_B, INPUT);
}

uint8_t readBatteryPct() {
#if ENABLE_BATTERY_ADC
  uint32_t mv = analogReadMilliVolts(PIN_BATTERY_ADC) * 2;
  return batteryMvToPct(static_cast<uint16_t>(mv));
#else
  return 95;
#endif
}

bool sendOnChannel(uint8_t ch, const DorisSensorPacket& pkt) {
  esp_wifi_set_channel(ch, WIFI_SECOND_CHAN_NONE);
  esp_now_peer_info_t peer{};
  memcpy(peer.peer_addr, stationMac, 6);
  peer.channel = ch;
  peer.encrypt = false;
  esp_now_del_peer(stationMac);
  if (esp_now_add_peer(&peer) != ESP_OK) return false;

  ackReceived = false;
  ackSuccess = false;
  if (esp_now_send(stationMac, reinterpret_cast<const uint8_t*>(&pkt), sizeof(pkt)) != ESP_OK) {
    return false;
  }
  uint32_t waitStart = millis();
  while (!ackReceived && millis() - waitStart < 40UL) {
    delay(1);
  }
  return ackSuccess;
}

void sendPacket(bool wet, uint16_t raw_adc) {
  DorisSensorPacket pkt{};
  pkt.magic = SENSOR_PACKET_MAGIC;
  pkt.version = SENSOR_PACKET_VERSION;
  pkt.sensor_id = SENSOR_ID;
  pkt.seq = ++seqCounter;
  pkt.wet = wet ? 1 : 0;
  pkt.battery_pct = readBatteryPct();
  pkt.raw_adc = raw_adc;
  pkt.crc8 = dorisCrc8(reinterpret_cast<const uint8_t*>(&pkt), sizeof(pkt) - 1);

  digitalWrite(PIN_STATUS_LED, LOW);  // Nháy LED xanh (Active LOW)
  if (isBroadcastMac(stationMac)) {
    for (uint8_t ch = 1; ch <= 13; ++ch) {
      sendOnChannel(ch, pkt);
    }
  } else {
    if (!sendOnChannel(lastChannel, pkt)) {
      for (uint8_t ch = 1; ch <= 13; ++ch) {
        if (sendOnChannel(ch, pkt)) {
          lastChannel = ch;
          break;
        }
      }
    }
  }
  digitalWrite(PIN_STATUS_LED, HIGH);
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("\n=== DORIS SENSOR KHOI DONG ===");

  pinMode(PIN_STATUS_LED, OUTPUT);
  digitalWrite(PIN_STATUS_LED, HIGH);
  pinMode(PIN_PROBE_ADC, INPUT);
  pinMode(PIN_PROBE_EXCITE, INPUT);
  pinMode(PIN_PROBE_B, INPUT);

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  if (esp_now_init() == ESP_OK) {
    esp_now_register_send_cb(onEspNowSent);
    Serial.println("[ESP-NOW] San sang");
  }
}

void loop() {
  const uint32_t now_ms = millis();
  if (now_ms - lastSampleMs < SAMPLE_INTERVAL_MS) {
    delay(20);
    return;
  }
  lastSampleMs = now_ms;

  uint16_t adc_fwd = 4095, adc_rev = 0;
  readElectrodes(adc_fwd, adc_rev);
  const bool sampleWet = isWetReading(adc_fwd, adc_rev, WET_FWD_THRESHOLD, WET_REV_THRESHOLD);
  const bool confirmedWet = voter.push(sampleWet);

  Serial.printf("[Sensor #%d] fwd=%u rev=%u votes=%u/5 state=%s\n",
                SENSOR_ID, adc_fwd, adc_rev, voter.wetVotes(),
                confirmedWet ? "WET" : "DRY");

  if (confirmedWet != lastSentWet || (now_ms - lastSendMs >= HEARTBEAT_INTERVAL_MS)) {
    lastSentWet = confirmedWet;
    lastSendMs = now_ms;
    sendPacket(confirmedWet, adc_fwd);
  }

#if USE_DEEP_SLEEP
  esp_sleep_enable_timer_wakeup(HEARTBEAT_INTERVAL_MS * 1000ULL);
  esp_deep_sleep_start();
#endif
}
