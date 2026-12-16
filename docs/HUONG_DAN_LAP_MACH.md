# Hướng Dẫn Lắp Mạch Phần Cứng — Dự Án DORIS

Tài liệu này hướng dẫn chi tiết cách đấu nối dây, hàn linh kiện và kiểm tra an toàn cho **3 cụm phần cứng DORIS** (`DORIS Station`, `DORIS Sensor`, `DORIS Lamp`), khớp **100%** với sơ đồ chân trong `firmware/doris-station/config.h`, `firmware/doris-sensor/config.h` và `firmware/doris-lamp/doris-lamp.ino`.

> [!CAUTION]
> **NGUYÊN TẮC AN TOÀN ĐIỆN BẮT BUỘC**
> - **Tuyệt đối không đưa điện lưới 220V vào trong vỏ thiết bị.** Chỉ cấp nguồn bằng Adapter rời **5V 2A** hợp quy.
> - **Cẩn thận với pin Li-ion 18650 / LiPo:** Luôn kiểm tra đúng cực `+` (đỏ) và `-` (đen) trước khi cắm vào mạch sạc/UPS. Không để 2 đầu dây pin chạm nhau gây chập nổ.

---

## 1. Chọn phương án lắp mạch

| Phương án | Bo mạch chính | Phù hợp cho |
|---|---|---|
| **Phương án A — MVP (Khuyên dùng cho đồ án)** | `ESP32-C3 SuperMini` + `Nguồn 5V trực tiếp qua mạch 5V cái` | Gọn nhẹ, ít mối hàn, chi phí thấp, chạy đủ 4 mức cảnh báo + loa + đèn. `DORIS Lamp` dùng pin + mạch tăng áp + LED trắng rọi sàn. |
| **Phương án B — Bản Full** | `ESP32 DevKit V1 (30 chân)` | Có thêm cảm biến `Hall A3144`, mạch ngắt sạc `AO3401 VBUS` và đèn pin `ATtiny85` tự động. |

---

## 2. Cụm 1 — DORIS Station (Thân trạm gắn tường)

### 2.1. Sơ đồ khối nguồn & điều khiển

```mermaid
flowchart LR
    Adapter["Adapter 5V 2A"] -->|"5V + GND"| Fem["Mạch nguồn 5V cái (chia đều song song)"]
    Fem -->|"5V + GND"| ESP["ESP32 (5V / VIN)"]
    Fem -->|"5V + GND"| LED["Dải LED SK6812/WS2812B"]
    Fem -->|"5V + GND"| DFP["DFPlayer Mini + Loa 3W"]
```

### 2.2. Bảng nối chân chi tiết (khớp `config.h`)

| Chức năng | Chân `ESP32-C3 SuperMini` | Chân `ESP32 DevKit V1` | Kết nối phần cứng |
|---|---|---|---|
| **Nguồn 5V vào** | `5V` | `VIN` (`5V`) | Nối vào cực `5V+` của mạch nguồn `5V` cái |
| **Mass chung** | `GND` | `GND` | Nối chung `GND` từ mạch `5V` cái với LED, DFPlayer, Nút bấm |
| **Dải LED thước đo** | `GPIO3` (`PIN_LED_DATA`) | `GPIO18` | Qua **điện trở `330Ω`** nối tiếp vào chân `DIN` của dải LED |
| **Còi Piezo 5V** | `GPIO5` (`PIN_PIEZO`) | `GPIO23` | Chân `+` còi Piezo thụ động (`-` nối `GND`) |
| **Nút Tắt tiếng / Báo nhầm** | `GPIO6` (`PIN_BTN_MUTE`) | `GPIO27` | 1 chân nút nối `GPIO`, chân còn lại nối `GND` |
| **Nút Lau nhà (15p)** | `GPIO7` (`PIN_BTN_MOP`) | `GPIO32` | 1 chân nút nối `GPIO`, chân còn lại nối `GND` |
| **Nút Test / Reset AI** | `GPIO10` (`PIN_BTN_TEST`) | `GPIO33` | 1 chân nút nối `GPIO`, chân còn lại nối `GND` |
| **DFPlayer TX → ESP RX** | `GPIO20` (`PIN_DF_RX`) | `GPIO16` | Nối trực tiếp chân `TX` của DFPlayer |
| **ESP TX → DFPlayer RX** | `GPIO21` (`PIN_DF_TX`) | `GPIO17` | Qua **điện trở `1 kΩ`** nối vào chân `RX` của DFPlayer (chống rè loa) |
| **Cảm biến Hall (Bản Full)** | `GPIO0` *(tùy chọn)* | `GPIO26` | Chân `OUT` của `A3144` (chân `VCC` nối `3.3V`, `GND` nối `GND`) |
| **Công tắc VBUS (Bản Full)** | *(không dùng)* | `GPIO25` | Điều khiển Gate `AO3401` cấp `5V` ra cổng `USB-C` sạc đèn pin |

### 2.2b. Sơ đồ đấu dây trực quan (ESP32-C3 SuperMini — Bản MVP)

#### 1) Sơ đồ chân vật lý `ESP32-C3 SuperMini`
*(Nhìn từ mặt trên có chip & nút bấm, cổng USB-C hướng lên trên)*

```text
                        ┌───[ USB-C ]───┐
   Còi Piezo (+) <───── │ GPIO5     5V  │ ─────> Thanh 5V chung (từ mạch 5V cái)
   Nút Mute / Báo nhầm  │ GPIO6     GND │ ─────> Mass chung (GND)
   Nút Lau nhà (15p)    │ GPIO7     3V3 │        (Không dùng)
   LED xanh trên bo     │ GPIO8   GPIO4 │        (Không dùng)
   (Strapping - bỏ)     │ GPIO9   GPIO3 │ ─────> Trở 330Ω -> DIN Dải LED
   Nút Test / Reset AI  │ GPIO10  GPIO2 │        (Không dùng)
   DFPlayer TX ───────> │ GPIO20  GPIO1 │        (Không dùng)
   DFPlayer RX (qua 1k) │ GPIO21  GPIO0 │        (Tùy chọn Hall)
                        └───────────────┘
```
> **Lưu ý:** Trên một số bo `ESP32-C3 SuperMini`, chữ in trên mạch có thể ghi `5, 6, 7...` hoặc `TX` (`GPIO21`), `RX` (`GPIO20`). Luôn đối chiếu đúng vị trí vật lý theo sơ đồ trên.

#### 2) Sơ đồ đấu nối cụm Âm thanh (`DFPlayer Mini` + `Loa 3W` + `Còi Piezo 5V`)
*(Đặt DFPlayer mặt có khe thẻ nhớ hướng lên trên, khe thẻ ở phía trên; vết khuyết nhỏ góc trên-trái là chân 1 `VCC`)*

```text
  ESP32-C3 SuperMini                     DFPlayer Mini (Mặt trên)
  ┌────────────────┐                   ┌─────[ Khe microSD ]─────┐
  │            5V  │ ─────────────────>│ 1. VCC           BUSY 16│
  │ GPIO21 (TX)    │ ──[ Trở 1 kΩ ]───>│ 2. RX             USB-15│
  │ GPIO20 (RX)    │ <─────────────────│ 3. TX             USB+14│
  │                │                   │ 4. DAC_R         ADKEY2 13│
  │                │                   │ 5. DAC_L         ADKEY1 12│
  │                │   ┌────────────── │ 6. SPK_1            IO2 11│
  │            GND │ ──┼──────────────>│ 7. GND            IO1 10│
  └────────────────┘   │   ┌────────── │ 8. SPK_2           IO0  9│
                       │   │           └─────────────────────────┘
                       │   │
                       ▼   ▼
                    [  Loa 3W  ]  (2 dây loa nối SPK_1 & SPK_2, không phân cực)

  Còi Piezo 5V:
  ESP32 GPIO5 ──────────> Chân (+) Còi Piezo (chân dài)
  ESP32 GND   ──────────> Chân (-) Còi Piezo (chân ngắn)
```

#### 3) Sơ đồ đấu nối cụm Hiển thị (`LED`) & `3 Nút bấm vật lý`

```text
  Dải LED thước đo (SK6812 RGBW / WS2812B):
    5V  ─────────────────────────────────> 5V  (Dải LED)
    GPIO3 ──[ Trở 330 Ω ]────────────────> DIN (Chú ý chiều mũi tên DIN -> DOUT)
    GND ─────────────────────────────────> GND (Dải LED)

  3 Nút bấm vật lý (nhấn kéo xuống GND):
    GPIO6  ──[ Nút Mute / Báo nhầm ]──┐
    GPIO7  ──[ Nút Lau nhà 15p     ]──┼──> GND
    GPIO10 ──[ Nút Test / Reset AI ]──┘
```

#### 4) Sơ đồ tổng quan kết nối chân `ESP32-C3 SuperMini`

```mermaid
flowchart LR
    C3["ESP32-C3 SuperMini"]
    C3 -->|"GPIO21 qua 1kΩ"| DF_RX["DFPlayer RX"]
    DF_TX["DFPlayer TX"] -->|"GPIO20"| C3
    C3 -->|"GPIO5"| PIEZO["Còi Piezo 5V"]
    C3 -->|"GPIO3 qua 330Ω"| LED["Dải LED DIN"]
    BTN["3 Nút bấm"] -->|"GPIO6, GPIO7, GPIO10"| C3
```

### 2.3. Sơ đồ chia nguồn 5V trực tiếp qua mạch 5V cái

```text
  [Adapter 5V 2A] ──► [Mạch nguồn 5V cái]
                         ├── 5V+ ──┬──► Bo #1 (5V)
                         │         ├──► DFPlayer Mini (VCC)
                         │         └──► Dải LED (5V)
                         └── GND ──┴──► GND chung (Bo #1, DFPlayer, LED, Piezo, 3 Nút)
```
> **Lưu ý:** Chia đều song song (hình sao) từ mạch `5V` cái, **không** đấu nối tiếp nguồn từ ESP32 hay qua dải LED để tránh sụt áp gây rè loa hoặc reset mạch. Khi cần cắm cáp USB-C máy tính vào Bo #1 để nạp code, **phải rút Adapter khỏi mạch 5V cái trước**.

### 2.4. Quy trình lắp ráp & kiểm tra bằng đồng hồ vạn năng
1. Cắm Adapter `5V 2A` vào **mạch nguồn 5V cái**, đo đầu ra `5V+ / GND` đạt `4.9V – 5.2V`.
2. Hàn dây chia nhánh song song đều từ mạch `5V` cái tới: chân `5V/GND` của ESP32, chân `VCC/GND` của DFPlayer và `5V/GND` của dải LED.
3. Nối dải LED `SK6812/WS2812B` qua trở `330Ω` vào `PIN_LED_DATA` (`GPIO3`).
4. Nối `DFPlayer Mini` (`SPK_1` & `SPK_2` -> `Loa 3W`, `RX` qua trở `1kΩ` -> `PIN_DF_TX`, `TX` -> `PIN_DF_RX`).
5. Nối 3 nút bấm và còi Piezo.
6. **Kiểm tra thông mạch** giữa `5V` và `GND`, giữa `3.3V` và `GND` bằng đồng hồ vạn năng trước khi cắm điện.

---

## 3. Cụm 2 — DORIS Sensor (Cảm biến ngập không dây)

Dùng `ESP32-C3 SuperMini` + Pin LiPo `3.7V 300–500mAh` + mạch sạc `TP4056` + 2 vít Inox 316 đặt sát đáy hộp.

```text
  PIN_PROBE_EXCITE (GPIO3) ──[ 10 kΩ ]──┬──> Điện cực Inox A
                                        │
  PIN_PROBE_ADC    (GPIO0) ─────────────┘

  PIN_PROBE_B      (GPIO4) ────────────────> Điện cực Inox B

  Pin LiPo 3.7V ──> [TP4056] ──(5V/BAT+)──> Chân 5V (hoặc BAT+) & GND của ESP32-C3
```

- **Chống nước:** Khoan 2 lỗ nhỏ ở đáy hộp cảm biến, vặn 2 vít Inox 316 xuyên qua đáy sao cho đầu vít chạm sát mặt sàn (`~1 mm`). Bơm keo silicone quanh chân vít bên trong hộp để chống nước thấm vào mạch.

---

## 4. Cụm 3 — DORIS Lamp (Đèn pin tháo rời)

### 4.1. Phương án đơn giản (Khuyên dùng — Thuần phần cứng, KHÔNG cần nạp code)
Sử dụng **Pin 3.7V** (`18650` hoặc LiPo) + **Công tắc ON/OFF** + **Mạch tăng áp `3.7V → 5V`** + **LED trắng `5V` (LED rọi sàn)** *(tùy chọn thêm mạch sạc `TP4056` nếu muốn sạc trực tiếp qua USB-C)*.

```mermaid
flowchart LR
    BAT["Pin 3.7V (18650 / LiPo)"] --> SW["Công tắc ON/OFF"]
    SW --> BOOST["Mạch tăng áp 3.7V → 5V"]
    BOOST --> LED["LED trắng 5V (LED rọi sàn)"]
```

```text
  [Bản cơ bản]
  Pin 3.7V (+) ──► [Công tắc ON/OFF] ──► [Tăng áp IN+]   [Tăng áp OUT+ (5V)] ──► (+) LED trắng 5V
  Pin 3.7V (-) ────────────────────────► [Tăng áp IN-]   [Tăng áp OUT- (GND)] ──► (-) LED trắng 5V

  [Tùy chọn có mạch sạc TP4056]
  Pin 3.7V (+ / -) ──► [TP4056 B+ / B-]   [TP4056 OUT+] ──► [Công tắc] ──► [Tăng áp IN+]
                                          [TP4056 OUT-] ─────────────────► [Tăng áp IN-]
```

**Quy trình lắp ráp 5 bước:**
1. Kiểm tra đúng cực `+` / `-` của pin `3.7V` (đỏ `+`, đen `-`).
2. Hàn dây `+` pin qua **Công tắc ON/OFF** rồi mới vào `IN+` mạch tăng áp (đặt công tắc trước mạch tăng áp để khi tắt không bị hao pin không tải).
3. Cấp nguồn thử vào mạch tăng áp, dùng đồng hồ vạn năng đo `OUT+ / OUT-`; nếu là mạch chỉnh áp (`MT3608`), vặn biến trở về đúng **`5.0V`** trước khi hàn LED.
4. Hàn `OUT+` vào cực `+` và `OUT-` vào cực `-` của **LED trắng `5V`** *(nếu dùng bóng LED trắng `3V` trần chưa có điện trở, phải nối tiếp thêm trở hạn dòng)*.
5. Dán nam châm Neodymium ở đáy vỏ đèn pin để hít vào hốc trên thân trạm DORIS Station.

### 4.2. Phương án Full (`ATtiny85` — Tự động bật sáng khi rút trạm, tùy chọn)
- `PB0` (Pin 5) → Gate MOSFET `AO3400` → `3×AMC7135` → LED trắng ấm.
- `PB1` (Pin 6) → Điện trở `330Ω` → LED báo pin yếu.
- `PB2` (Pin 7) → Điểm giữa cầu chia áp `10kΩ + 10kΩ` từ `VBUS` cổng `USB-C` cái (nhớ hàn 2 điện trở `5.1kΩ` từ `CC1`, `CC2` xuống `GND` để nhận sạc 5V).
- `PB3` (Pin 2) → Nút nhấn nguồn nối `GND`.

---

## 5. Xử lý lỗi phần cứng thường gặp

| Hiện tượng | Nguyên nhân | Cách khắc phục |
|---|---|---|
| **Loa DFPlayer bị rè hoặc kêu "tạch tạch"** | Thiếu trở `1kΩ` trên dây TX→RX hoặc nguồn 5V yếu | Hàn thêm trở `1kΩ` nối tiếp `PIN_DF_TX -> RX`; lấy nhánh `5V` riêng trực tiếp từ mạch `5V` cái, thêm tụ `100µF` song song nguồn DFPlayer. |
| **ESP32 tự reset khi đèn sáng trắng hoặc loa nói** | Sụt áp nguồn 5V | Dùng Adapter `5V 2A` tốt và dây nguồn đủ to; chia nhánh song song từ mạch `5V` cái; giảm `ledBrightness` xuống `150` trong `set_config`. |
| **DORIS Lamp bật công tắc nhưng LED không sáng hoặc nhanh tụt pin** | Chưa chỉnh mạch tăng áp lên `5V` hoặc đặt công tắc sau mạch tăng áp | Đo lại `OUT+ / OUT-` đạt `5.0V` và kiểm tra đúng cực `+ / -` LED; dời công tắc lên trước `IN+` của mạch tăng áp. |
| **Cảm biến không nhận nước hoặc báo ướt liên tục** | Ngưỡng `WET_FWD_THRESHOLD` chưa khớp hoặc 2 vít chạm nhau | Mở Serial Monitor của Sensor (`115200 baud`), xem giá trị `fwd` và `rev` khi khô/ướt rồi chỉnh lại trong `doris-sensor/config.h`. |
| **Cảm biến Hall A3144 không nhận nam châm** | Lắp ngược mặt nam châm | `A3144` là cảm biến đơn cực (unipolar): lật ngược mặt nam châm lại gần mặt có chữ của `A3144`. |
