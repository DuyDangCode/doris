#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "../doris-station/doris_logic.h"
#include "../doris-sensor/sensor_logic.h"

int main() {
  using namespace doris;

  // 1. Khớp kích thước & CRC-8 giữa Station và Sensor
  static_assert(sizeof(doris::DorisSensorPacket) == sizeof(doris_sensor::DorisSensorPacket),
                "Packet size mismatch");
  doris_sensor::DorisSensorPacket tx{};
  tx.magic = doris_sensor::SENSOR_PACKET_MAGIC;
  tx.version = doris_sensor::SENSOR_PACKET_VERSION;
  tx.sensor_id = 1;
  tx.seq = 42;
  tx.wet = 1;
  tx.battery_pct = 88;
  tx.raw_adc = 1450;
  tx.crc8 = doris_sensor::dorisCrc8(reinterpret_cast<const uint8_t*>(&tx), sizeof(tx) - 1);

  doris::DorisSensorPacket rx{};
  std::memcpy(&rx, &tx, sizeof(rx));
  assert(validateSensorPacket(rx));
  rx.wet = 0;  // Đảo bit -> CRC phải phát hiện lỗi
  assert(!validateSensorPacket(rx));

  // 2. Đối chiếu AI Local với web/src/lib/doris-engine.ts
  EnvironmentData dryEnv{0.0f, 2.0f, 1.1f, false};
  EnvironmentData heavyEnv{65.0f, 85.0f, 1.72f, true};
  assert(computeFloodProbability(dryEnv) < 0.30f);
  assert(computeFloodProbability(heavyEnv) >= 0.65f);

  // 3. Kiểm tra tự học Online SGD & khóa Test Mode
  DorisAiWeights w = resetAiWeights();
  assert(!onlineSgdUpdate(w, heavyEnv, 0.0f, true));  // Không học khi test_mode = true
  assert(std::fabs(w.w0 - (-2.3f)) < 1e-5f);

  const float beforeFalse = computeFloodProbability(heavyEnv, w);
  assert(onlineSgdUpdate(w, heavyEnv, 0.0f, false, 0.2f));
  assert(computeFloodProbability(heavyEnv, w) < beforeFalse);
  assert(w.w1 >= 0.0f && w.w2 >= 0.0f && w.w3 >= 0.0f);

  w = resetAiWeights();
  assert(std::fabs(w.w0 - (-2.3f)) < 1e-5f);

  // 4. State Machine: Mức 0, 1, 2, 3, Lau nhà, Tắt tiếng, Mất điện, Lỗi cảm biến
  StationInput in;
  in.env = dryEnv;
  in.test_mode = false;
  in.virtual_sensor = {true, 100, false, false, 10};
  assert(evaluateDorisState(in).alert_level == 0);  // test_mode OFF -> bỏ qua virtual_sensor

  in.test_mode = true;
  in.virtual_sensor = {true, 45, false, false, 10};
  assert(evaluateDorisState(in).alert_level == 2);

  in.mop_active = true;
  assert(evaluateDorisState(in).alert_level == 0);  // Lau nhà chặn Mức 2

  in.virtual_sensor.wet_duration_s = 650;
  in.muted = true;
  StationOutput lvl3 = evaluateDorisState(in);
  assert(lvl3.alert_level == 3);        // Mức 3 bỏ qua Lau nhà
  assert(lvl3.muted == false);          // Mức 3 ép bật còi
  assert(lvl3.floor_led_on == true);    // Bật LED rọi sàn
  assert(lvl3.vbus_enable == false);    // Ngắt VBUS để đèn pin tự sáng
  assert(lvl3.lamp_docked == false);

  // Mất điện giữ nguyên mức hiện tại & ngắt VBUS
  in.virtual_sensor = {false, 0, true, false, 10};
  in.mop_active = false;
  in.env = dryEnv;
  StationOutput outage = evaluateDorisState(in);
  assert(outage.alert_level == 0);
  assert(outage.power_outage == true);
  assert(outage.vbus_enable == false);

  // Lỗi cảm biến không bao giờ báo an toàn
  in.virtual_sensor = {false, 0, false, true, 10};
  StationOutput fault = evaluateDorisState(in);
  assert(fault.sensor_fault == true);

  // 5. Sensor Registry (2 cảm biến DORIS Plus + deduplication)
  SensorRegistry reg;
  std::memcpy(&rx, &tx, sizeof(rx));
  reg.ingest(rx, 1000);
  reg.ingest(rx, 1500);  // Trùng lặp -> bỏ qua
  assert(reg.anyWet());
  assert(!reg.hasFault(20000, 45000, 20000));
  assert(reg.hasFault(70000, 45000, 20000));  // Mất heartbeat > 45s -> báo lỗi

  // 6. Sensor WetVoter (3/5 mẫu) & isWetReading
  assert(doris_sensor::isWetReading(1500, 2400, 2800, 1200));
  assert(!doris_sensor::isWetReading(3900, 100, 2800, 1200));
  doris_sensor::WetVoter voter;
  assert(!voter.push(true));
  assert(!voter.push(true));
  assert(voter.push(true));   // (T,T,T) = 3/3 -> WET
  assert(voter.push(false));  // (T,T,T,F) = 3/4 -> WET
  assert(voter.push(false));  // (T,T,T,F,F) = 3/5 -> WET
  assert(!voter.push(false)); // (F,T,T,F,F) = 2/5 -> DRY

  assert(doris_sensor::batteryMvToPct(3300) == 0);
  assert(doris_sensor::batteryMvToPct(4200) == 100);

  std::printf("ALL FIRMWARE UNIT TESTS PASSED!\n");
  return 0;
}
