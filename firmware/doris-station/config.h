#pragma once

// =============================================================================
// CẤU HÌNH NHANH DORIS STATION (CHỈ CẦN SỬA CÁC DÒNG DƯỚI ĐÂY TRƯỚC KHI NẠP)
// =============================================================================

// 1. Chọn bo mạch: 1 = ESP32-C3 SuperMini (khuyên dùng MVP), 0 = ESP32 DevKit V1
#ifndef BOARD_ESP32_C3_SUPERMINI
#define BOARD_ESP32_C3_SUPERMINI 1
#endif

// 2. Chọn loại LED dây: 1 = SK6812 RGBW (4 màu), 0 = WS2812B (3 màu)
#define LED_TYPE_SK6812_RGBW 1
#define LED_COUNT 18

// 3. Wi-Fi chính & Wi-Fi dự phòng (Hotspot 4G điện thoại khi mang đi chấm đồ án)
//    Lưu ý: ESP32 chỉ kết nối Wi-Fi băng tần 2.4 GHz (không dùng 5 GHz).
#define WIFI_SSID_1 "PhuongAnh3"
#define WIFI_PASS_1 "0938999953"

#define WIFI_SSID_2 "DORIS_HOTSPOT_4G"
#define WIFI_PASS_2 "12345678"

#define WIFI_SSID_3 ""
#define WIFI_PASS_3 ""

// 4. Địa chỉ Web Next.js (Vercel hoặc IP LAN khi chạy npm run dev, không có dấu / cuối)
#define API_BASE_URL "http://192.168.1.28:3000"

// 5. Token bảo mật (để trống "" nếu chưa đặt DORIS_DEVICE_TOKEN trên Vercel)
#define DEVICE_TOKEN ""
#define DEVICE_ID "doris-station-01"

// =============================================================================
// TÙY CHỌN MODULE PHẦN CỨNG & CHU KỲ HOẠT ĐỘNG
// =============================================================================
#define ENABLE_DFPLAYER 1    // 1 = Bật loa giọng nói DFPlayer Mini
#define ENABLE_PIEZO 1       // 1 = Bật còi Piezo 5V
#define ENABLE_BATTERY_ADC 0 // 1 = Đọc % pin qua cầu chia áp (0 = mặc định 95%)
#define ENABLE_MAINS_SENSE 0 // 1 = Đọc mất điện lưới từ Adapter 5V (trước UPS)

#if BOARD_ESP32_C3_SUPERMINI
#define ENABLE_HALL_SENSOR 0 // C3 MVP mặc định 0 (đặt 1 nếu gắn Hall ở GPIO0)
#define ENABLE_VBUS_CTRL 0   // C3 MVP mặc định 0
#else
#define ENABLE_HALL_SENSOR 1 // ESP32 DevKit V1 bản Full bật sẵn Hall
#define ENABLE_VBUS_CTRL 1   // ESP32 DevKit V1 bản Full bật sẵn VBUS
#endif

#define DEFAULT_TEST_MODE false
#define POLL_INTERVAL_MS 2500UL
#define TELEMETRY_HEARTBEAT_MS 5000UL
#define SENSOR_TIMEOUT_MS 45000UL
#define STARTUP_GRACE_MS 20000UL

// Ngưỡng đọc chia áp 5V Adapter (trước UPS, qua cầu chia áp 10k + 10k -> ~2.5V)
#define MAINS_PRESENT_MV 1500

// =============================================================================
// SƠ ĐỒ CHÂN PHẦN CỨNG (KHÔNG ĐỤNG CHÂN STRAPPING & CHỈ DÙNG ADC1 VỚI WI-FI)
// =============================================================================
#if BOARD_ESP32_C3_SUPERMINI
#define PIN_BATTERY_ADC 0 // ADC1_CH0 (nếu ENABLE_BATTERY_ADC == 1)
#define PIN_MAINS_SENSE 1 // ADC1_CH1: Cầu chia áp 10k/10k từ 5V Adapter
#define PIN_LED_DATA 3    // Qua điện trở 330 Ohm -> DIN LED dây
#define PIN_FLOOR_LED 4   // Gate MOSFET AO3400 (kèm trở kéo xuống 10k)
#define PIN_PIEZO 5       // Còi Piezo 5V
#define PIN_BTN_MUTE 6    // Nút Tắt tiếng (nhấn ngắn) / Báo nhầm (giữ >= 1.5s)
#define PIN_BTN_MOP 7     // Nút Lau nhà 15 phút
#define PIN_STATUS_LED 8  // LED xanh trên bo mạch (Active LOW)
#define PIN_BTN_TEST 10   // Nút Test Mode (nhấn ngắn) / Reset AI (giữ >= 4s)
#define PIN_DF_RX 20      // ESP32-C3 RX <- DFPlayer TX
#define PIN_DF_TX 21      // ESP32-C3 TX -> trở 1k -> DFPlayer RX
#define PIN_HALL_SENSOR 0 // Dùng chung GPIO0 nếu bật Hall và tắt Battery ADC
#define PIN_VBUS_CTRL -1  // Không dùng trên C3 MVP
#else
// ESP32 DevKit V1 (30 chân) - Bản Full
#define PIN_BATTERY_ADC 34 // ADC1_CH6 (Input only)
#define PIN_MAINS_SENSE 35 // ADC1_CH7 (Input only)
#define PIN_DF_RX 16       // UART2 RX <- DFPlayer TX
#define PIN_DF_TX 17       // UART2 TX -> trở 1k -> DFPlayer RX
#define PIN_LED_DATA 18    // Qua điện trở 330 Ohm -> DIN LED dây
#define PIN_FLOOR_LED 19   // Gate MOSFET AO3400
#define PIN_PIEZO 23       // Còi Piezo 5V
#define PIN_VBUS_CTRL 25   // Gate AO3401 cấp 5V sạc đèn pin
#define PIN_HALL_SENSOR 26 // Cảm biến Hall A3144 (INPUT_PULLUP)
#define PIN_BTN_MUTE 27    // Nút Tắt tiếng / Báo nhầm
#define PIN_BTN_MOP 32     // Nút Lau nhà 15 phút
#define PIN_BTN_TEST 33    // Nút Test Mode / Reset AI
#define PIN_STATUS_LED 2   // LED xanh trên bo mạch (Active HIGH)
#endif
