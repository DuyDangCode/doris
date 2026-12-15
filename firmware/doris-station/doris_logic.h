#pragma once

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace doris {

static constexpr uint16_t SENSOR_PACKET_MAGIC = 0xD051;
static constexpr uint8_t SENSOR_PACKET_VERSION = 1;
static constexpr size_t MAX_SENSORS = 2;

struct __attribute__((packed)) DorisSensorPacket {
  uint16_t magic;
  uint8_t version;
  uint8_t sensor_id;
  uint32_t seq;
  uint8_t wet;
  uint8_t battery_pct;
  uint16_t raw_adc;
  uint8_t crc8;
};

static_assert(sizeof(DorisSensorPacket) == 13, "DorisSensorPacket must be 13 bytes");

inline uint8_t dorisCrc8(const uint8_t* data, size_t len) {
  uint8_t crc = 0x00;
  for (size_t i = 0; i < len; ++i) {
    crc ^= data[i];
    for (int b = 0; b < 8; ++b) {
      if (crc & 0x80) {
        crc = static_cast<uint8_t>((crc << 1) ^ 0x07);
      } else {
        crc = static_cast<uint8_t>(crc << 1);
      }
    }
  }
  return crc;
}

inline bool validateSensorPacket(const DorisSensorPacket& pkt) {
  if (pkt.magic != SENSOR_PACKET_MAGIC) return false;
  if (pkt.version != SENSOR_PACKET_VERSION) return false;
  if (pkt.sensor_id == 0 || pkt.sensor_id > MAX_SENSORS) return false;
  const uint8_t expected =
      dorisCrc8(reinterpret_cast<const uint8_t*>(&pkt), sizeof(DorisSensorPacket) - 1);
  return pkt.crc8 == expected;
}

struct EnvironmentData {
  float rain_mm_h = 0.0f;
  float rain_forecast_6h_mm = 0.0f;
  float tide_m = 1.15f;
  bool tide_rising = false;
};

struct VirtualSensorData {
  bool sensor_wet = false;
  uint32_t wet_duration_s = 0;
  bool power_loss = false;
  bool sensor_fault = false;
  uint16_t time_scale = 10;
};

struct DorisAiWeights {
  float w0 = -2.3f;
  float w1 = 2.1f;
  float w2 = 1.6f;
  float w3 = 2.4f;
  float w4 = 0.65f;
};

inline DorisAiWeights resetAiWeights() { return DorisAiWeights{}; }

inline float clamp01(float v) {
  if (v < 0.0f) return 0.0f;
  if (v > 1.0f) return 1.0f;
  return v;
}

inline float clampRange(float v, float lo, float hi) {
  if (v < lo) return lo;
  if (v > hi) return hi;
  return v;
}

/**
 * Mô hình Logistic Regression cục bộ trên ESP32.
 * Khớp công thức computeFloodProbability() trong web/src/lib/doris-engine.ts.
 */
inline float computeFloodProbability(const EnvironmentData& env,
                                     const DorisAiWeights& w = DorisAiWeights{}) {
  const float x1 = clamp01(env.rain_mm_h / 80.0f);
  const float x2 = clamp01(env.rain_forecast_6h_mm / 100.0f);
  const float x3 = clamp01((env.tide_m - 1.0f) / 0.85f);
  const float x4 = env.tide_rising ? 1.0f : 0.0f;

  const float z = w.w0 + w.w1 * x1 + w.w2 * x2 + w.w3 * x3 + w.w4 * x4;
  const float prob = 1.0f / (1.0f + expf(-z));
  return roundf(prob * 100.0f) / 100.0f;
}

/**
 * Tự học trực tuyến 1 bước SGD.
 * Tuyệt đối không học khi đang bật Test Mode để tránh làm lệch trọng số thật.
 */
inline bool onlineSgdUpdate(DorisAiWeights& w,
                            const EnvironmentData& env,
                            float label_y,
                            bool test_mode,
                            float lr = 0.05f) {
  if (test_mode) return false;

  const float x1 = clamp01(env.rain_mm_h / 80.0f);
  const float x2 = clamp01(env.rain_forecast_6h_mm / 100.0f);
  const float x3 = clamp01((env.tide_m - 1.0f) / 0.85f);
  const float x4 = env.tide_rising ? 1.0f : 0.0f;

  const float y_hat = computeFloodProbability(env, w);
  const float err = label_y - y_hat;

  w.w0 = clampRange(w.w0 + lr * err, -6.0f, 2.0f);
  w.w1 = clampRange(w.w1 + lr * err * x1, 0.0f, 6.0f);
  w.w2 = clampRange(w.w2 + lr * err * x2, 0.0f, 6.0f);
  w.w3 = clampRange(w.w3 + lr * err * x3, 0.0f, 6.0f);
  w.w4 = clampRange(w.w4 + lr * err * x4, -2.0f, 4.0f);
  return true;
}

struct SensorSlot {
  bool seen = false;
  bool wet = false;
  uint8_t battery_pct = 100;
  uint32_t last_seq = 0;
  uint32_t last_seen_ms = 0;
  uint32_t wet_since_ms = 0;
};

struct SensorRegistry {
  SensorSlot slots[MAX_SENSORS];

  void ingest(const DorisSensorPacket& pkt, uint32_t now_ms) {
    if (!validateSensorPacket(pkt)) return;
    SensorSlot& slot = slots[pkt.sensor_id - 1];
    if (slot.seen && pkt.seq == slot.last_seq && (now_ms - slot.last_seen_ms) < 2000UL) {
      return;  // Bỏ qua gói trùng lặp khi Sensor quét nhiều kênh
    }
    slot.seen = true;
    slot.last_seq = pkt.seq;
    slot.last_seen_ms = now_ms;
    slot.battery_pct = pkt.battery_pct;

    const bool is_wet = pkt.wet != 0;
    if (is_wet && !slot.wet) {
      slot.wet_since_ms = now_ms;
    } else if (!is_wet) {
      slot.wet_since_ms = 0;
    }
    slot.wet = is_wet;
  }

  bool anyWet() const {
    for (size_t i = 0; i < MAX_SENSORS; ++i) {
      if (slots[i].seen && slots[i].wet) return true;
    }
    return false;
  }

  uint32_t maxWetDurationSec(uint32_t now_ms) const {
    uint32_t max_s = 0;
    for (size_t i = 0; i < MAX_SENSORS; ++i) {
      if (slots[i].seen && slots[i].wet && slots[i].wet_since_ms > 0 && now_ms >= slots[i].wet_since_ms) {
        const uint32_t s = (now_ms - slots[i].wet_since_ms) / 1000UL;
        if (s > max_s) max_s = s;
      }
    }
    return max_s;
  }

  bool hasFault(uint32_t now_ms, uint32_t timeout_ms, uint32_t grace_ms) const {
    bool any_seen = false;
    for (size_t i = 0; i < MAX_SENSORS; ++i) {
      if (!slots[i].seen) continue;
      any_seen = true;
      if ((now_ms - slots[i].last_seen_ms) > timeout_ms) return true;
      if (slots[i].battery_pct < 15) return true;
    }
    if (!any_seen && now_ms > grace_ms) return true;
    return false;
  }
};

struct StationInput {
  EnvironmentData env;
  VirtualSensorData virtual_sensor;
  DorisAiWeights weights;
  bool test_mode = false;
  bool real_sensor_wet = false;
  uint32_t real_wet_duration_s = 0;
  bool real_power_outage = false;
  bool real_sensor_fault = false;
  bool mop_active = false;
  bool muted = false;
  bool lamp_docked = true;
  uint32_t lamp_docked_duration_ms = 1000;
  uint8_t battery_pct = 95;
  uint32_t uptime_s = 0;
};

struct StationOutput {
  uint8_t alert_level = 0;
  float ai_flood_prob = 0.0f;
  bool test_mode = false;
  bool power_outage = false;
  bool sensor_fault = false;
  bool mop_active = false;
  bool muted = false;
  bool lamp_docked = true;
  bool floor_led_on = false;
  bool vbus_enable = false;
  uint8_t battery_pct = 95;
  bool real_sensor_wet = false;
  uint32_t uptime_s = 0;
  char reason[96] = {0};
};

inline StationOutput evaluateDorisState(const StationInput& in) {
  StationOutput out;
  out.ai_flood_prob = computeFloodProbability(in.env, in.weights);
  out.test_mode = in.test_mode;
  out.mop_active = in.mop_active;
  out.battery_pct = in.battery_pct;
  out.real_sensor_wet = in.real_sensor_wet;
  out.uptime_s = in.uptime_s;

  const bool sensor_wet = in.test_mode ? in.virtual_sensor.sensor_wet : in.real_sensor_wet;
  const uint32_t wet_duration_s =
      in.test_mode ? in.virtual_sensor.wet_duration_s : in.real_wet_duration_s;
  out.power_outage = in.test_mode ? in.virtual_sensor.power_loss : in.real_power_outage;
  out.sensor_fault = in.test_mode ? in.virtual_sensor.sensor_fault : in.real_sensor_fault;

  if (out.sensor_fault) {
    out.alert_level = 0;
    snprintf(out.reason, sizeof(out.reason),
             "Loi cam bien - Trang nhay cham (khong bao an toan)");
  } else if (sensor_wet && wet_duration_s >= 600) {
    out.alert_level = 3;
    snprintf(out.reason, sizeof(out.reason),
             "Nuoc dang (uot >= 10 phut) - Do nhay + coi hu");
  } else if (sensor_wet && wet_duration_s >= 30) {
    if (in.mop_active) {
      out.alert_level = (out.ai_flood_prob >= 0.65f) ? 1 : 0;
      snprintf(out.reason, sizeof(out.reason),
               "Dang bat che do Lau nha (tam an Muc 2)");
    } else {
      out.alert_level = 2;
      snprintf(out.reason, sizeof(out.reason),
               "Nuoc dang vao nha (uot >= 30s) - Cam dang");
    }
  } else if (out.ai_flood_prob >= 0.65f) {
    out.alert_level = 1;
    snprintf(out.reason, sizeof(out.reason),
             "AI Local du bao nguy co ngap (%d%%)",
             static_cast<int>(roundf(out.ai_flood_prob * 100.0f)));
  } else {
    out.alert_level = 0;
    snprintf(out.reason, sizeof(out.reason),
             "Moi truong an toan, den ngu vang am");
  }

  // Nguyên tắc an toàn bất biến: Mức 3 luôn bật còi, bật rọi sàn, ngắt VBUS
  out.muted = (out.alert_level == 3) ? false : in.muted;
  out.floor_led_on = (out.alert_level == 3);
  out.lamp_docked = (out.power_outage || out.alert_level == 3) ? false : in.lamp_docked;

  // Cấp VBUS sạc đèn pin khi có điện lưới, đèn đang cắm đủ 300ms, và không ở Mức 3
  out.vbus_enable =
      (!out.power_outage) && in.lamp_docked && (in.lamp_docked_duration_ms >= 300) &&
      (out.alert_level < 3);

  return out;
}

}  // namespace doris
