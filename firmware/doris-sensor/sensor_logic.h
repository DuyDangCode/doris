#pragma once

#include <stddef.h>
#include <stdint.h>

namespace doris_sensor {

static constexpr uint16_t SENSOR_PACKET_MAGIC = 0xD051;
static constexpr uint8_t SENSOR_PACKET_VERSION = 1;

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

/**
 * Xác nhận nước bằng cả 2 pha xung đảo cực để chống nhiễu 1 chiều và ngưng tụ ẩm.
 */
inline bool isWetReading(uint16_t adc_fwd,
                         uint16_t adc_rev,
                         uint16_t fwd_threshold,
                         uint16_t rev_threshold) {
  return (adc_fwd <= fwd_threshold) && (adc_rev >= rev_threshold);
}

/**
 * Bỏ phiếu 3/5 mẫu trong 3 giây (chống báo giả khi văng giọt nước).
 */
struct WetVoter {
  bool samples[5] = {false, false, false, false, false};
  uint8_t idx = 0;
  uint8_t count = 0;

  bool push(bool is_wet) {
    samples[idx] = is_wet;
    idx = static_cast<uint8_t>((idx + 1) % 5);
    if (count < 5) ++count;
    return wetVotes() >= 3;
  }

  uint8_t wetVotes() const {
    uint8_t v = 0;
    for (uint8_t i = 0; i < count; ++i) {
      if (samples[i]) ++v;
    }
    return v;
  }
};

inline uint8_t batteryMvToPct(uint16_t mv) {
  if (mv <= 3300) return 0;
  if (mv >= 4200) return 100;
  return static_cast<uint8_t>(((mv - 3300UL) * 100UL) / 900UL);
}

}  // namespace doris_sensor
