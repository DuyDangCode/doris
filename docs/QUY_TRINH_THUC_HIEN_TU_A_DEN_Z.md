# Quy Trình Thực Hiện Dự Án DORIS Từ A–Z (Dành Cho Người Mới)

Tài liệu này là **lộ trình từng bước một** để bạn đi từ 2 bo mạch `ESP32-C3 SuperMini` trần đến **toàn bộ hệ thống DORIS hoàn chỉnh** (Web 3D + AI Local + Đèn cảnh báo 4 mức + Âm thanh tiếng Việt + Cảm biến không dây + Pin dự phòng mất điện).

> **Nguyên tắc vàng:** Làm theo thứ tự **Nạp code & Test từng phần TRƯỚC → Lắp dây cuốn chiếu SAU**. Tuyệt đối không hàn kín hết mới nạp code.

### 4 Quy Tắc An Toàn Điện Bắt Buộc

1. **Không có điện 220V trong mạch:** Chỉ dùng củ sạc/Adapter **5V 2A** hợp quy.
2. **Rút điện trước khi đấu dây:** Luôn rút cáp USB-C và ngắt nguồn pin trước khi cắm hoặc hàn thêm dây mới.
3. **Không cấp 2 nguồn 5V cùng lúc:** Khi đã nối mạch UPS 5V vào chân `5V` của ESP32, phải **ngắt nguồn UPS** trước khi cắm cáp USB-C vào máy tính để nạp lại code.
4. **Đặt mạch trên mặt khô cách điện:** Đặt trên bàn gỗ, nhựa, bìa giấy — không đặt lên vỏ laptop nhôm.

---

## [x] Bước 0 — Chuẩn bị linh kiện, cáp & cài đặt Arduino IDE

### 1. Thao tác cụ thể

1. **Kiểm tra cáp USB:** Dùng **cáp USB-A → USB-C có truyền dữ liệu** (không dùng cáp C-to-C hoặc cáp chỉ sạc).
2. **Cài gói Board `esp32` trong Arduino IDE:**
   - Vào _File → Preferences → Additional Boards Manager URLs_, dán:
     `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
   - Vào _Tools → Board → Boards Manager_, tìm **`esp32`** (by Espressif Systems) → **Install**.
3. **Cài đúng 3 thư viện** (_Tools → Manage Libraries_):
   - `Adafruit NeoPixel` (by Adafruit)
   - `ArduinoJson` (by Benoit Blanchon, bản 7.x)
   - `DFRobotDFPlayerMini` (by DFRobot)
4. **Cấu hình menu `Tools` cho `ESP32-C3 SuperMini`:**
   - **Board:** `ESP32C3 Dev Module`
   - **USB CDC On Boot:** **`Enabled`** _(bắt buộc để thấy chữ trên Serial Monitor)_
5. **Cấp quyền cổng USB trên Linux** _(nếu dùng Linux)_:
   ```bash
   sudo usermod -aG dialout $USER
   ```
   _(Sau đó đăng xuất và đăng nhập lại máy tính; hoặc chạy tạm `sudo chmod 666 /dev/ttyACM0` mỗi lần cắm)._

### 2. Kết quả đầu ra mong đợi

- Khi cắm bo `ESP32-C3 SuperMini` vào máy tính, mục **Tools → Port** hiện `/dev/ttyACM0` (Linux) hoặc `COMx` (Windows).

### 3. Lỗi sai thường gặp & cách xử lý

- **Không thấy Port nào:** Đổi sang cáp USB-A → USB-C có dây dữ liệu; hoặc giữ nút `BOOT` rồi cắm cáp vào máy tính, chờ 1 giây mới thả `BOOT`.
- **Lỗi `Permission denied: '/dev/ttyACM0'`:** Chưa đăng xuất sau khi chạy `usermod` — chạy nhanh `sudo chmod 666 /dev/ttyACM0` rồi bấm Upload ngay.

---

## [x] Bước 1 — Test mạch trần ESP32-C3 SuperMini (Bo #1 và Bo #2)

### 1. Thao tác cụ thể

1. Mở file `firmware/test-esp32c3/test-esp32c3.ino` trong Arduino IDE.
2. Kiểm tra lại `Tools → USB CDC On Boot: Enabled` và đúng `Port`.
3. Bấm **Upload** cho **Bo #1** (làm Station) và làm tương tự cho **Bo #2** (làm Sensor).
4. Mở **Serial Monitor** (góc trên bên phải, chọn **`115200 baud`**) và bấm nút **`RST`** trên mạch 1 cái.

### 2. Kết quả đầu ra mong đợi

- Đèn LED xanh trên bo mạch (`GPIO8`) nháy đều mỗi `0.5 giây`.
- Nhấn giữ nút **`BOOT`** (`GPIO9`) trên bo thấy LED xanh sáng đứng yên.
- Serial Monitor hiện: `=== ESP32-C3 SUPERMINI TEST OK ===`, `WiFi MAC: ...`, và `Tick #1, #2...`.

### 3. Lỗi sai thường gặp & cách xử lý

- **LED nháy nhưng Serial Monitor trắng trơn:** Quên bật `Tools → USB CDC On Boot: Enabled` hoặc chọn sai baudrate (phải là `115200`).
- **Bấm Upload bị treo `Connecting...`:** Giữ nút `BOOT` → bấm thả nút `RST` → thả `BOOT` → bấm Upload lại.

---

## [x] Bước 2 — Dựng Web Demo 3D & API

Bạn có 2 lựa chọn: chạy **Local LAN** (nhanh, test tại nhà) hoặc **Vercel** (ổn định khi mang đi chấm đồ án).

### 1. Thao tác cụ thể

- **Cách A — Chạy Local LAN:**
  ```bash
  cd web
  npm install
  npm run dev
  ```
  Lấy địa chỉ IP LAN của máy tính bằng lệnh `hostname -I` (ví dụ `192.168.1.15`). URL của bạn sẽ là `http://192.168.1.15:3000`.
- **Cách B — Deploy Vercel + Upstash Redis (Khuyên dùng khi đi chấm):**
  1. Đẩy code lên GitHub → vào `vercel.com` → **Add New Project** → chọn **Root Directory** là `web`.
  2. Tạo Redis miễn phí tại `upstash.com` → copy `UPSTASH_REDIS_REST_URL` và `UPSTASH_REDIS_REST_TOKEN` dán vào _Vercel → Settings → Environment Variables_.
  3. Bấm **Deploy**.

### 2. Kết quả đầu ra mong đợi

- Truy cập `<URL_CUA_BAN>/api/health` trên trình duyệt trả về `{"status":"ok","service":"doris-web-api",...}`.
- Truy cập `<URL_CUA_BAN>` hiện giao diện 3D DORIS.

### 3. Lỗi sai thường gặp & cách xử lý

- **ESP32 không gọi được Localhost:** Tuyệt đối không điền `http://localhost:3000` vào ESP32; phải dùng IP LAN (`http://192.168.x.x:3000`) và máy tính + ESP32 phải dùng chung 1 mạng Wi-Fi 2.4 GHz.

---

## [x] Bước 3 — Nạp firmware DORIS Station lên Bo #1 (mạch trần) & kết nối Web

### 1. Thao tác cụ thể

1. Mở `firmware/doris-station/doris-station.ino`, chuyển sang tab **`config.h`** và sửa:
   - `WIFI_SSID_1` / `WIFI_PASS_1`: Tên & mật khẩu Wi-Fi **2.4 GHz**.
   - `WIFI_SSID_2` / `WIFI_PASS_2`: Hotspot 4G điện thoại (dự phòng).
   - `API_BASE_URL`: URL Web ở Bước 2 (không có dấu `/` ở cuối).
   - **Tạm thời đặt `#define ENABLE_MAINS_SENSE 0`** _(vì chưa gắn mạch chia áp nguồn, để `1` mạch sẽ tưởng đang mất điện)_.
2. Bấm **Upload** vào **Bo #1 (Station)** và mở Serial Monitor (`115200 baud`).
3. Gõ chữ **`t`** rồi Enter trong ô nhập của Serial Monitor để bật Test Mode, sau đó bấm các kịch bản trên Web và gõ **`s`** + Enter để xem trạng thái.

### 2. Kết quả đầu ra mong đợi

- Serial Monitor in IP Wi-Fi và `[ESP-NOW] San sang nhan cam bien`.
- Trang Web DORIS tự động chuyển sang badge xanh **`Phần cứng thật Online`**.

### 3. Lỗi sai thường gặp & cách xử lý

- **Wi-Fi báo `Offline mode`:** Kiểm tra lại Wi-Fi có phải băng tần **2.4 GHz** không (ESP32 không bắt được Wi-Fi 5 GHz) và kiểm tra đúng mật khẩu.

---

## [ ] Bước 4 — Nạp firmware DORIS Sensor lên Bo #2 & test ESP-NOW không dây

### 1. Thao tác cụ thể

1. Cắm **Bo #2 (Sensor)** vào máy tính, mở `firmware/doris-sensor/doris-sensor.ino` và bấm **Upload** (không cần sửa gì).
2. Mở Serial Monitor (`115200 baud`) của Bo #2, dùng 1 điện trở **`10 kΩ`** và 2 đoạn dây test theo sơ đồ:
   - `GPIO3` → `10 kΩ` → chạm chung với `GPIO0` (Đầu dò A).
   - `GPIO4` (Đầu dò B).
3. Nhúng 2 đầu dây A & B vào cốc nước sạch (chừa phần bo mạch ở trên khô ráo).

### 2. Kết quả đầu ra mong đợi

- Khi khô: `[Sensor #1] fwd=4095 rev=0 votes=0/5 state=DRY`.
- Khi nhúng nước ~2 giây: `votes=3/5 state=WET` và đèn xanh trên Bo #2 nháy nhẹ khi gửi ESP-NOW.
- Bo #1 (Station) nhận được tín hiệu không dây ngay cả khi tắt Wi-Fi.

### 3. Lỗi sai thường gặp & cách xử lý

- **Nhúng nước nhưng vẫn báo `DRY`:** Mở Serial Monitor xem `fwd` và `rev` thực tế khi nhúng nước, nếu nước quá tinh khiết có thể chỉnh `WET_FWD_THRESHOLD` lên `3200` và `WET_REV_THRESHOLD` xuống `800` trong `doris-sensor/config.h`.

---

## [ ] Bước 5 — Chuẩn bị thẻ nhớ microSD & lắp test cụm Âm thanh

### 1. Thao tác cụ thể

1. Định dạng thẻ nhớ `microSD` sang **`FAT32`**.
2. Chạy lệnh tạo 6 file âm thanh (hoặc dùng Web TTS theo `firmware/audio/README.md`):
   ```bash
   pip install edge-tts
   python3 firmware/audio/generate_voices.py
   ```
   Chép thư mục `firmware/audio/mp3/` vào gốc thẻ nhớ (`/mp3/0001.mp3` .. `/mp3/0006.mp3`) rồi cắm thẻ vào **DFPlayer Mini**.
3. Rút cáp Bo #1, nối dây:
   - `DFPlayer VCC` → `5V`, `GND` → `GND`
   - `DFPlayer SPK_1` & `SPK_2` → `Loa 3W`
   - `DFPlayer TX` → `GPIO20` (`PIN_DF_RX`)
   - `DFPlayer RX` → **qua điện trở `1 kΩ`** → `GPIO21` (`PIN_DF_TX`)
   - Còi Piezo 5V: chân `+` → `GPIO5` (`PIN_PIEZO`), chân `-` → `GND`.

   **Sơ đồ đấu dây trực quan cụm Âm thanh** *(chi tiết thêm xem tại [docs/HUONG_DAN_LAP_MACH.md](HUONG_DAN_LAP_MACH.md#22b-sơ-đồ-đấu-dây-trực-quan-esp32-c3-supermini--bản-mvp))*:
   ```text
     ESP32-C3 SuperMini                     DFPlayer Mini (Mặt trên)
     ┌────────────────┐                   ┌─────[ Khe microSD ]─────┐
     │            5V  │ ─────────────────>│ 1. VCC           BUSY 16│
     │ GPIO21 (TX)    │ ──[ Trở 1 kΩ ]───>│ 2. RX             USB-15│
     │ GPIO20 (RX)    │ <─────────────────│ 3. TX             USB+14│
     │                │   ┌────────────── │ 6. SPK_1            IO2 11│
     │            GND │ ──┼──────────────>│ 7. GND            IO1 10│
     └────────────────┘   │   ┌────────── │ 8. SPK_2           IO0  9│
                          │   │           └─────────────────────────┘
                          ▼   ▼
                       [  Loa 3W  ]  (không phân cực +/-)

     Còi Piezo 5V:  GPIO5 ──> Chân (+) dài   |   GND ──> Chân (-) ngắn
   ```

4. Cắm lại cáp USB Bo #1, mở Web chọn preset `1 · Chuẩn bị (AI)` và `3 · Nước dâng`.

### 2. Kết quả đầu ra mong đợi

- Serial Monitor báo `[DFPlayer] San sang`.
- Loa phát rõ tiếng Việt khi chuyển mức; còi Piezo kêu bíp ở Mức 2 và hú 2 tông ở Mức 3.

### 3. Lỗi sai thường gặp & cách xử lý

- **Loa bị rè hoặc kêu "tạch tạch":** Quên gắn điện trở `1 kΩ` trên dây `GPIO21 → DFPlayer RX`.

---

## [ ] Bước 6 — Lắp cụm Hiển thị (LED) & 3 Nút bấm vật lý

### 1. Thao tác cụ thể

Rút cáp Bo #1 trước khi nối:

1. **Dải LED thước đo (`SK6812 RGBW` hoặc `WS2812B`):**
   - Kiểm tra `LED_TYPE_SK6812_RGBW` trong `config.h` (`1` nếu dùng SK6812, `0` nếu dùng WS2812B).
   - Nối `5V` → `5V`, `GND` → `GND`, `GPIO3` → **qua điện trở `330 Ω`** → chân **`DIN`** (chú ý chiều mũi tên trên dây LED).
2. **LED trắng rọi sàn (Mức 3):** `GPIO4` → `Gate` MOSFET `AO3400` (kèm trở `10 kΩ` từ `Gate` xuống `GND`).
3. **3 Nút bấm vật lý:** nối 1 chân vào `GND`, chân còn lại lần lượt vào `GPIO6` (Tắt tiếng / giữ 1.5s Báo nhầm), `GPIO7` (Lau nhà 15p), `GPIO10` (Test / giữ 1.5s Reset AI).

   **Sơ đồ đấu dây trực quan cụm Hiển thị & Nút bấm:**
   ```text
     Dải LED:   5V ──> 5V | GPIO3 ──[ Trở 330 Ω ]──> DIN | GND ──> GND
     Rọi sàn:   5V ──> (+) LED (-) ──> Drain (D) [AO3400] Source (S) ──> GND
                                           ▲
                                        Gate (G) ──┬──[ Trở 10 kΩ ]──> GND
                                                   └─────────────────< GPIO4
     3 Nút bấm: GPIO6 / GPIO7 / GPIO10 ──[ Nút nhấn ]──> GND
   ```

### 2. Kết quả đầu ra mong đợi

- Mức 0 sáng vàng ấm, Mức 1 xanh dương thở, Mức 2 cam dâng cột, Mức 3 đỏ nháy + sáng LED rọi sàn.
- Bấm 3 nút vật lý thấy Web cập nhật trạng thái tương ứng.

### 3. Lỗi sai thường gặp & cách xử lý

- **LED không sáng hoặc sáng loạn màu:** Kiểm tra xem có hàn nhầm đầu `DOUT` thay vì `DIN` không, hoặc chọn sai `LED_TYPE_SK6812_RGBW` (`1` vs `0`).

---

## [ ] Bước 7 — Hoàn thiện cụm Cảm biến chống nước & Đèn pin (`DORIS Lamp`)

### 1. Thao tác cụ thể

1. **DORIS Sensor:** Hàn pin LiPo `3.7V` qua mạch sạc `TP4056` cấp nguồn cho Bo #2. Khoan 2 lỗ đáy hộp, vặn 2 vít Inox 316 chạm sát sàn (`~1 mm`), bơm keo silicone bịt kín chân vít bên trong hộp.
2. **DORIS Lamp (MVP):** Dán nam châm Neodymium ở đáy đèn pin mini sạc USB-C để hít vào hốc trên thân trạm.

### 2. Kết quả đầu ra mong đợi

- Đặt cảm biến vào khay nước nông, nước không lọt vào bo mạch; rút đèn pin ra bấm bật sáng bình thường.

---

## [ ] Bước 8 — Lắp khối Nguồn dự phòng UPS 5V + Cầu chia áp mất điện

### 1. Thao tác cụ thể

1. **Nạp code lần cuối TRƯỚC khi nối UPS:** Mở `firmware/doris-station/config.h`, đổi lại **`#define ENABLE_MAINS_SENSE 1`**, bấm **Upload** vào Bo #1, sau đó **rút cáp USB-C khỏi máy tính**.
2. **Hàn cầu chia áp phát hiện mất điện (lấy TRƯỚC mạch UPS):**
   ```text
   Adapter 5V+ ──┬──> [Cầu chì PTC 1A] ──> [UPS 5V IN+]
                 │
              [10 kΩ]
                 ├──> GPIO1 (PIN_MAINS_SENSE)
              [10 kΩ]
                 │
   Adapter GND ──┴──> GND chung
   ```
3. **Đo kiểm bằng đồng hồ vạn năng trước khi cắm vào ESP32:**
   - Đầu ra UPS đo được `4.9V – 5.2V`.
   - Điểm giữa cầu chia áp đo được `~2.45V – 2.6V` (**tuyệt đối ≤ 3.3V**).
   - Không có thông mạch (chập) giữa `5V` và `GND`.
4. Nối đầu ra `5V` và `GND` của UPS vào chân `5V` và `GND` của Bo #1 + dải LED + DFPlayer.

### 2. Kết quả đầu ra mong đợi

- Cắm Adapter `5V 2A`: trạm chạy bình thường.
- Rút Adapter `5V 2A`: trạm không bị tắt/reset, giữ nguyên màu đèn hiện tại và loa đọc _"Mất điện. Một, ngắt cầu dao..."_.

### 3. Lỗi sai thường gặp & cách xử lý

- **Rút điện lưới nhưng trạm không báo mất điện:** Do lấy nhầm nhánh chia áp **SAU** mạch UPS thay vì **TRƯỚC** mạch UPS.

---

## [ ] Bước 9 — Đóng vỏ & Nghiệm thu Full Hệ Thống (7 bài test hội đồng)

| STT | Kịch bản test               | Thao tác                                               | Kết quả đạt yêu cầu                                     |
| --- | --------------------------- | ------------------------------------------------------ | ------------------------------------------------------- |
| 1   | **Mức 0 (Bình thường)**     | Cấp điện, cảm biến khô                                 | Web hiện `Phần cứng thật Online`, đèn vàng ấm           |
| 2   | **Mức 1 (AI dự báo)**       | Bấm preset `1 · Chuẩn bị (AI)`                         | Sau `~2–3s` đèn xanh dương thở + loa nhắc kê đồ         |
| 3   | **Chống báo giả (Lau nhà)** | Bấm nút `Lau nhà` → nhúng cảm biến                     | Đèn không nhảy Mức 2 trong 15 phút                      |
| 4   | **Mức 2 (Nước vào nhà)**    | Tắt Lau nhà → nhúng nước `≥ 30s` (hoặc bật Test Mode)  | Đèn cam dâng cột + bíp ngắn + loa báo                   |
| 5   | **Mức 3 + Mất điện**        | Giữ ướt `≥ 10p` (hoặc tua `60x` khi Test) → rút sạc 5V | Đèn đỏ nháy + rọi sàn + còi hú; rút điện vẫn chạy pin   |
| 6   | **Lỗi cảm biến**            | Rút pin DORIS Sensor                                   | Sau `45s` đèn trắng nháy chậm + báo _"Cảm biến bị lỗi"_ |
| 7   | **An toàn khi mất Wi-Fi**   | Tắt Wi-Fi/Hotspot → nhúng cảm biến vào nước            | Trạm vẫn kích hoạt đầy đủ Mức 2 & Mức 3 tại chỗ         |
