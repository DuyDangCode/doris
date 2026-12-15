#pragma once

// =============================================================================
// CẤU HÌNH DORIS SENSOR (ESP32-C3 SUPERMINI)
// =============================================================================

// 1 = Cảm biến chính ở cửa trước; 2 = Cảm biến phụ (bộ DORIS Plus)
#define SENSOR_ID 1

// Mặc định FF:FF:FF:FF:FF:FF = tự động phát quét kênh 1..13, KHÔNG cần sửa MAC.
// Nếu muốn tiết kiệm pin tối đa khi chạy thực tế, hãy dán MAC của Station vào đây.
#define STATION_MAC {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF}

// Sơ đồ chân trên ESP32-C3 SuperMini (chỉ dùng ADC1 để đọc ổn định cùng ESP-NOW)
#define PIN_PROBE_ADC 0      // ADC1_CH0 nối trực tiếp Điện cực A
#define PIN_BATTERY_ADC 1    // ADC1_CH1 nối cầu chia áp pin LiPo (100k + 100k)
#define PIN_PROBE_EXCITE 3   // Qua điện trở 10k Ohm nối vào Điện cực A
#define PIN_PROBE_B 4        // Nối trực tiếp Điện cực B
#define PIN_STATUS_LED 8     // LED xanh trên bo mạch (Active LOW)

// Ngưỡng nhận diện nước (ADC 12-bit: 0..4095)
// Khô: pha thuận ~4095, pha đảo ~0. Có nước: pha thuận giảm, pha đảo tăng.
#define WET_FWD_THRESHOLD 2800
#define WET_REV_THRESHOLD 1200

#define SAMPLE_INTERVAL_MS 600UL
#define HEARTBEAT_INTERVAL_MS 10000UL
#define ENABLE_BATTERY_ADC 0  // Đặt 1 nếu đã hàn cầu chia áp pin LiPo vào GPIO1
#define USE_DEEP_SLEEP 0      // 0 = luôn thức (tiện demo), 1 = Deep Sleep tiết kiệm pin
