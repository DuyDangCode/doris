# Hướng Dẫn Đẩy Code, Cài Đặt & Nghiệm Thu — Dự Án DORIS

Làm theo đúng **6 bước** dưới đây, bạn sẽ đưa toàn bộ hệ thống **DORIS** (Web + AI + Trạm đèn + Cảm biến không dây) vào hoạt động hoàn chỉnh chỉ trong khoảng **30 phút**.

---

## Bước 1 — Deploy Web & API lên Vercel (hoặc chạy Local)

### 1.1. Chạy thử trên máy tính (Local)
```bash
cd web
npm install
npm run dev
```
Mở trình duyệt tại `http://localhost:3000`. Nếu muốn ESP32 thật kết nối vào máy tính qua Wi-Fi cùng mạng LAN, dùng địa chỉ IP LAN của máy (ví dụ `http://192.168.1.15:3000`).

### 1.2. Deploy lên Vercel (Khuyên dùng khi đi chấm đồ án)
1. Đẩy thư mục dự án lên GitHub.
2. Vào [vercel.com](https://vercel.com) → **Add New Project** → chọn repo và đặt **Root Directory** là `web`.
3. Tạo database miễn phí trên [upstash.com](https://upstash.com) (Redis) để lưu trạng thái giữa các lần gọi API.
4. Trong **Vercel → Settings → Environment Variables**, thêm các biến sau (tham khảo `web/.env.example`):
   - `UPSTASH_REDIS_REST_URL`: URL REST của Upstash.
   - `UPSTASH_REDIS_REST_TOKEN`: Token REST của Upstash.
   - `DORIS_DEVICE_TOKEN`: *(Tùy chọn)* Chuỗi bí mật bất kỳ, ví dụ `doris-2026`.
5. Bấm **Deploy** và kiểm tra đường dẫn `https://<ten-app>.vercel.app/api/health` trả về `{"status":"ok",...}` là thành công.

---

## Bước 2 — Chuẩn bị thẻ nhớ microSD cho DFPlayer Mini

1. Định dạng thẻ nhớ `microSD` sang **`FAT32`**.
2. Chạy lệnh tạo âm thanh (hoặc xem [firmware/audio/README.md](../firmware/audio/README.md) nếu dùng Web TTS):
   ```bash
   pip install edge-tts
   python3 firmware/audio/generate_voices.py
   ```
3. Chép thư mục `firmware/audio/mp3/` vào **thư mục gốc** của thẻ nhớ sao cho bên trong thẻ nhớ có đúng:
   `/mp3/0001.mp3` đến `/mp3/0006.mp3`.

---

## Bước 3 — Cài đặt Arduino IDE & Thư viện

1. Tải **Arduino IDE 2.x** và thêm URL Board ESP32 vào *File → Preferences → Additional Boards Manager URLs*:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
2. Vào *Tools → Board → Boards Manager*, tìm **`esp32`** (by Espressif Systems) và bấm **Install**.
3. Vào *Tools → Manage Libraries* (Library Manager), cài đúng **3 thư viện** sau:
   - `Adafruit NeoPixel` (by Adafruit)
   - `ArduinoJson` (by Benoit Blanchon, bản 7.x)
   - `DFRobotDFPlayerMini` (by DFRobot)

> [!IMPORTANT]
> **Lưu ý cực kỳ quan trọng cho `ESP32-C3 SuperMini`:**
> Trong menu **Tools** của Arduino IDE, chọn Board **`ESP32C3 Dev Module`** và **BẮT BUỘC** bật:
> **`USB CDC On Boot: Enabled`** (nếu để Disabled, bạn sẽ không thấy chữ gì trên Serial Monitor).

*(Nếu dùng PlatformIO CLI: chỉ cần chạy `pio run -t upload` trong từng thư mục `firmware/doris-station/` hoặc `firmware/doris-sensor/`, mọi thư viện và cờ `USB_CDC_ON_BOOT` đã được cấu hình sẵn trong `platformio.ini`.)*

---

## Bước 4 — Nạp Firmware cho DORIS Station (`firmware/doris-station/`)

1. Mở file `firmware/doris-station/doris-station.ino` trong Arduino IDE.
2. Chuyển sang tab **`config.h`** và sửa đúng 5 thông tin đầu file:
   - `BOARD_ESP32_C3_SUPERMINI`: `1` (C3 SuperMini) hoặc `0` (ESP32 DevKit V1).
   - `LED_TYPE_SK6812_RGBW`: `1` (SK6812 RGBW) hoặc `0` (WS2812B).
   - `WIFI_SSID_1` / `WIFI_PASS_1`: Wi-Fi phòng chấm đồ án (**chỉ dùng băng tần 2.4 GHz**).
   - `WIFI_SSID_2` / `WIFI_PASS_2`: Hotspot 4G phát từ điện thoại để dự phòng.
   - `API_BASE_URL`: Dán URL Vercel của bạn (ví dụ `https://doris-demo.vercel.app`, không có dấu `/` ở cuối).
3. Cắm cáp USB-C vào mạch Station, chọn đúng cổng COM/tty và bấm **Upload**.
4. Mở **Serial Monitor** (`115200 baud`), thấy dòng `[WiFi] ...` và `[ESP-NOW] San sang nhan cam bien` là thành công.

---

## Bước 5 — Nạp Firmware cho DORIS Sensor (`firmware/doris-sensor/`)

1. Mở file `firmware/doris-sensor/doris-sensor.ino` trong Arduino IDE.
2. Chọn Board `ESP32C3 Dev Module` (`USB CDC On Boot: Enabled`) và bấm **Upload** (mặc định dùng broadcast quét kênh `1..13`, **không cần sửa MAC**).
3. Mở Serial Monitor (`115200 baud`), nhúng 2 đầu vít Inox vào cốc nước:
   - Khi khô: `state=DRY` (`fwd ~4095, rev ~0`).
   - Khi chạm nước: `votes=3/5 state=WET`.

---

## Bước 6 — DORIS Lamp (Không cần nạp code cho bản đơn giản)

> **Lưu ý:** Bản `DORIS Lamp` đơn giản (**Pin 3.7V + Công tắc + Mạch tăng áp 5V + LED trắng rọi sàn**) là mạch thuần phần cứng, **không cần nạp code** — bạn có thể bỏ qua bước này và xem sơ đồ đấu dây tại [`docs/HUONG_DAN_LAP_MACH.md`](HUONG_DAN_LAP_MACH.md#4-cụm-3--doris-lamp-đèn-pin-tháo-rời).

*(Chỉ dành cho Bản Full `ATtiny85` tùy chọn:)*
1. Mở `firmware/doris-lamp/doris-lamp.ino` (cần cài core `ATTinyCore` trong Arduino IDE).
2. Chọn Board `ATtiny25/45/85 (No bootloader)`, Chip `ATtiny85`, Clock **`8 MHz (internal)`**.
3. Kết nối mạch nạp (USBasp hoặc Arduino Uno làm *Arduino as ISP*), bấm **Burn Bootloader** 1 lần để đặt fuse 8MHz, sau đó bấm **Upload Using Programmer**.

---

## Bước 7 — Kịch bản nghiệm thu End-to-End (Diễn tập hội đồng)

1. **Mức 0 (Bình thường):** Cấp nguồn Station + Sensor khô. Web hiển thị badge xanh **`Phần cứng thật Online`**, đèn Station sáng vàng ấm `2700–3000K`.
2. **Mức 1 (AI dự báo):** Trên Web bấm preset **`1 · Chuẩn bị (AI)`**. Sau `~2–3s`, đèn chuyển **xanh dương gợn sóng**, loa phát *"Tối nay có nguy cơ ngập..."*.
3. **Chống báo giả (Lau nhà):** Bấm nút **`Lau nhà`** trên đèn (hoặc trên Web), nhúng cảm biến vào nước → đèn **không** báo Mức 2 trong 15 phút.
4. **Mức 2 (Nước vào nhà):** Tắt Lau nhà, nhúng cảm biến vào khay nước `≥ 30 giây` (hoặc bật nút **`Test`** trên đèn và kéo thanh trượt Web) → đèn chuyển **cam dâng theo cột**, bíp ngắn + loa báo.
5. **Mức 3 (Nước dâng) + Đèn pin dự phòng:** Giữ ướt `≥ 10 phút` (hoặc dùng `time_scale = 60x` khi Test) → đèn **đỏ nháy + còi hú + loa**. Bật công tắc `DORIS Lamp` để kiểm tra chiếu sáng rọi sàn độc lập bằng pin + mạch tăng áp (có thể bật giả lập mất điện trên Web ở Test Mode).
6. **Lỗi cảm biến:** Rút pin DORIS Sensor → sau 45 giây trạm chuyển **trắng nháy chậm** + báo *"Cảm biến bị lỗi"*.
7. **Mất Wi-Fi:** Tắt Wi-Fi/Hotspot → nhúng cảm biến vào nước vẫn kích hoạt đầy đủ Mức 2 & Mức 3 tại chỗ.

### Xử lý lỗi nạp code thường gặp
- **Không nạp được vào `ESP32-C3 SuperMini`:** Giữ nút `BOOT` trên mạch, bấm nút `RESET` 1 cái rồi thả `BOOT` ra để đưa mạch vào chế độ nạp, sau đó bấm Upload.
- **Không kết nối được Wi-Fi:** Kiểm tra lại tên Wi-Fi có phải băng tần **2.4 GHz** không (ESP32 không bắt được Wi-Fi 5 GHz).
