#pragma once

// =============================================================================
// CẤU HÌNH NHANH DORIS STATION (CHỈ CẦN SỬA CÁC DÒNG DƯỚI ĐÂY TRƯỚC KHI NẠP)
// =============================================================================

// 1. Chọn bo mạch: 1 = ESP32-C3 SuperMini (khuyên dùng MVP), 0 = ESP32 DevKit V1
#ifndef BOARD_ESP32_C3_SUPERMINI
#define BOARD_ESP32_C3_SUPERMINI 1
#endif

// 2. Chọn loại LED dây: 1 = SK6812 RGBW (4 màu), 0 = WS2812B (3 màu)
#define LED_TYPE_SK6812_RGBW 0
#define LED_COUNT 60

// 3. Wi-Fi chính & Wi-Fi dự phòng (Hotspot 4G điện thoại khi mang đi chấm đồ án)
//    Lưu ý: ESP32 chỉ kết nối Wi-Fi băng tần 2.4 GHz (không dùng 5 GHz).
#define WIFI_SSID_1 "Oppo " // Lưu ý: tên Wi-Fi có dấu cách ở cuối
#define WIFI_PASS_1 "12345678"

#define WIFI_SSID_2 "DORIS_HOTSPOT_4G"
#define WIFI_PASS_2 "12345678"

#define WIFI_SSID_3 ""
#define WIFI_PASS_3 ""

// 4. Địa chỉ Web Next.js (Vercel hoặc IP LAN khi chạy npm run dev, không có dấu / cuối)
#define API_BASE_URL "http://192.168.215.103:3000"

// 5. Token bảo mật (để trống "" nếu chưa đặt DORIS_DEVICE_TOKEN trên Vercel)
#define DEVICE_TOKEN ""
#define DEVICE_ID "doris-station-01"

// =============================================================================
// TÙY CHỌN MODULE PHẦN CỨNG & CHU KỲ HOẠT ĐỘNG
// =============================================================================
#define ENABLE_DFPLAYER 1    // 1 = Bật loa giọng nói DFPlayer Mini
#define ENABLE_PIEZO 1       // 1 = Bật còi Piezo 5V
#define PIEZO_ACTIVE_LOW 0   // 1 = Module còi 3 chân kích mức thấp (LOW kêu, HIGH tắt); 0 = Còi thụ động 2 chân (tone)
#define MUTE_USE_TOGGLE_SWITCH 1 // 1 = Công tắc gạt (LOW = Tắt tiếng, HIGH = Bật tiếng); 0 = Nút nhấn nhả

#if BOARD_ESP32_C3_SUPERMINI
#define ENABLE_HALL_SENSOR 0 // C3 MVP mặc định 0 (đặt 1 nếu gắn Hall ở GPIO0)
#define ENABLE_VBUS_CTRL 0   // C3 MVP mặc định 0
#else
#define ENABLE_HALL_SENSOR 1 // ESP32 DevKit V1 bản Full bật sẵn Hall
#define ENABLE_VBUS_CTRL 1   // ESP32 DevKit V1 bản Full bật sẵn VBUS
#endif

#define DEFAULT_TEST_MODE true
#define POLL_INTERVAL_MS 2500UL
#define TELEMETRY_HEARTBEAT_MS 5000UL

// =============================================================================
// SƠ ĐỒ CHÂN PHẦN CỨNG (KHÔNG ĐỤNG CHÂN STRAPPING & CHỈ DÙNG ADC1 VỚI WI-FI)
// =============================================================================
#if BOARD_ESP32_C3_SUPERMINI
#define PIN_LED_DATA 3    // Qua điện trở 330 Ohm -> DIN LED dây
#define PIN_PIEZO 5       // Còi Piezo 5V
#define PIN_BTN_MUTE 6    // Nút Tắt tiếng (nhấn ngắn) / Báo nhầm (giữ >= 1.5s)
#define PIN_BTN_MOP 7     // Nút Lau nhà 15 phút
#define PIN_STATUS_LED 8  // LED xanh trên bo mạch (Active LOW)
#define PIN_BTN_TEST 10   // Nút Test Mode (nhấn ngắn) / Reset AI (giữ >= 4s)
#define PIN_DF_RX 20      // ESP32-C3 RX <- DFPlayer TX
#define PIN_DF_TX 21      // ESP32-C3 TX -> trở 1k -> DFPlayer RX
#define PIN_HALL_SENSOR 0 // GPIO0 nếu bật cảm biến Hall (mặc định tắt trên C3 MVP)
#define PIN_VBUS_CTRL -1  // Không dùng trên C3 MVP
#else
// ESP32 DevKit V1 (30 chân) - Bản Full
#define PIN_DF_RX 16       // UART2 RX <- DFPlayer TX
#define PIN_DF_TX 17       // UART2 TX -> trở 1k -> DFPlayer RX
#define PIN_LED_DATA 18    // Qua điện trở 330 Ohm -> DIN LED dây
#define PIN_PIEZO 23       // Còi Piezo 5V
#define PIN_VBUS_CTRL 25   // Gate AO3401 cấp 5V sạc đèn pin
#define PIN_HALL_SENSOR 26 // Cảm biến Hall A3144 (INPUT_PULLUP)
#define PIN_BTN_MUTE 27    // Nút Tắt tiếng / Báo nhầm
#define PIN_BTN_MOP 32     // Nút Lau nhà 15 phút
#define PIN_BTN_TEST 33    // Nút Test Mode / Reset AI
#define PIN_STATUS_LED 2   // LED xanh trên bo mạch (Active HIGH)
#endif
