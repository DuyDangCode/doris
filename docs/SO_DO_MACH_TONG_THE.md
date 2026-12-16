# Sơ Đồ Mạch Tổng Thể & Bảng Đấu Nối Từng Chân — Dự Án DORIS

Tài liệu này tổng hợp sơ đồ đấu nối hoàn chỉnh cho toàn hệ thống **DORIS (Bản MVP — dùng 2 bo `ESP32-C3 SuperMini`)**, khớp 100% với `firmware/doris-station/config.h` và `firmware/doris-sensor/config.h`.

---

## 1. Sơ đồ khối tổng thể (3 cụm thiết bị)

```mermaid
flowchart LR
    subgraph PWR["KHỐI NGUỒN 5V TRỰC TIẾP (CỤM 1)"]
        AD["Adapter 5V 2A"] -->|"5V+ / GND"| FEM["Mạch nguồn 5V cái (chia nguồn song song)"]
    end

    subgraph ST["CỤM 1: DORIS STATION (Bo #1 - ESP32-C3)"]
        ESP1["ESP32-C3 SuperMini #1"]
        DF["DFPlayer Mini + microSD"]
        SPK["Loa 3W"]
        PZ["Còi Piezo 5V"]
        LED["Dải LED SK6812/WS2812B"]
        BTN["3 Nút bấm (Mute / Mop / Test)"]
    end

    subgraph SN["CỤM 2: DORIS SENSOR (Bo #2 - ESP32-C3)"]
        LIPO["Pin LiPo 3.7V + TP4056"] -->|"OUT+ / OUT-"| ESP2["ESP32-C3 SuperMini #2"]
        ESP2 <-->|"GPIO0, GPIO3(10kΩ), GPIO4"| PROBE["2 Vít Inox 316 chạm sàn"]
    end

    subgraph LP["CỤM 3: DORIS LAMP (Đèn pin rời — thuần phần cứng)"]
        LP_BAT["Pin 3.7V (18650 / LiPo)"] --> LP_SW["Công tắc ON/OFF"]
        LP_SW --> LP_BOOST["Mạch tăng áp 3.7V → 5V"]
        LP_BOOST --> LP_LED["LED trắng 5V (LED rọi sàn)"]
    end

    FEM -->|"5V + GND (nhánh riêng)"| ESP1
    FEM -->|"5V + GND (nhánh riêng)"| DF
    FEM -->|"5V + GND (nhánh riêng)"| LED
    ESP1 -->|"GPIO21 -> 1kΩ -> RX"| DF
    DF -->|"TX -> GPIO20"| ESP1
    DF -->|"SPK_1, SPK_2"| SPK
    ESP1 -->|"GPIO5"| PZ
    ESP1 -->|"GPIO3 -> 330Ω -> DIN"| LED
    BTN -->|"GPIO6, GPIO7, GPIO10 -> GND"| ESP1
    ESP2 -.->|"Không dây ESP-NOW"| ESP1
```

---

## 2. Sơ đồ đấu nối chi tiết Cụm 1 — DORIS Station (Bo #1)

```text
================================================================================
                   KHỐI NGUỒN 5V TRỰC TIẾP (QUA MẠCH 5V CÁI)
================================================================================
  [Adapter 5V 2A] ──► [Mạch nguồn 5V cái (USB-C cái / Jack DC cái)]
                         ├── V+ (5V) ═════════► THANH 5V CHUNG (chia đều song song)
                         └── GND     ═════════► THANH GND CHUNG (chia đều song song)

================================================================================
                     THANH NGUỒN CHUNG (CHIA ĐỀU HÌNH SAO)
================================================================================
  THANH 5V CHUNG  ──┬──> Bo #1 (chân 5V)
                    ├──> DFPlayer Mini (chân 1: VCC)
                    └──> Dải LED thước đo (chân 5V)

  THANH GND CHUNG ──┬──> Bo #1 (chân GND)
                    ├──> DFPlayer Mini (chân 7: GND)
                    ├──> Còi Piezo 5V (chân - ngắn)
                    ├──> Dải LED thước đo (chân GND)
                    └──> 1 chân chung của cả 3 Nút bấm vật lý

================================================================================
                     ĐẤU DÂY TÍN HIỆU TỪ BO #1 (ESP32-C3)
================================================================================
                                    ┌───[ USB-C ]───┐
  Còi Piezo (+) (chân dài) ◄─────── │  5        5V  │ ◄── THANH 5V CHUNG
  Nút Mute / Báo nhầm ◄──────────── │  6        G   │ ◄── THANH GND CHUNG
  Nút Lau nhà (15p) ◄────────────── │  7       3V3  │ (bỏ trống)
  (LED trên bo - bỏ trống)          │  8         4  │ (bỏ trống)
  (Chân BOOT - bỏ trống)            │  9         3  │ ──[330Ω]──► DIN Dải LED
  Nút Test / Reset AI ◄──────────── │ 10         2  │ (bỏ trống)
  DFPlayer TX (chân 3) ───────────► │ 20         1  │ (bỏ trống)
  DFPlayer RX (chân 2) ◄──[1kΩ]──── │ 21         0  │ (bỏ trống)
                                    └───────────────┘

  * Riêng Loa 3W:  DFPlayer SPK_1 (chân 6) ──► Dây 1 Loa 3W
                   DFPlayer SPK_2 (chân 8) ──► Dây 2 Loa 3W
```

---

## 3. Sơ đồ đấu nối chi tiết Cụm 2 — DORIS Sensor (Bo #2)

```text
  [Pin LiPo 3.7V] ──(+)──► [TP4056 B+]    [TP4056 OUT+] ──► Bo #2 (chân 5V)
                  ──(-)──► [TP4056 B-]    [TP4056 OUT-] ──► Bo #2 (chân GND)

  Bo #2 (ESP32-C3 SuperMini):
    GPIO3 (PIN_PROBE_EXCITE) ──[ Trở 10 kΩ ]──┬──► Vít Inox A (đặt sát sàn ~1 mm)
    GPIO0 (PIN_PROBE_ADC)    ─────────────────┘
    GPIO4 (PIN_PROBE_B)      ────────────────────► Vít Inox B (đặt sát sàn ~1 mm)
```

---

## 4. Sơ đồ đấu nối chi tiết Cụm 3 — DORIS Lamp (Thuần phần cứng)

Bản đơn giản sử dụng **Pin 3.7V + Mạch tăng áp 5V + LED trắng (LED rọi sàn)**, **không cần nạp code**:

```text
  [Bản cơ bản — gọn nhất]
  [Pin 3.7V (18650 / LiPo)]
     ├── (+) ──► [Công tắc ON/OFF] ──► [Tăng áp IN+]   [Tăng áp OUT+ (5V)] ──► (+) [LED trắng 5V]
     └── (-) ────────────────────────► [Tăng áp IN-]   [Tăng áp OUT- (GND)] ──► (-) [LED trắng 5V]

  [Tùy chọn thêm mạch sạc TP4056 để sạc trực tiếp không cần tháo pin]
  [Pin 3.7V (+)] ──► [TP4056 B+]    [TP4056 OUT+] ──► [Công tắc] ──► [Tăng áp IN+] ──► ...
  [Pin 3.7V (-)] ──► [TP4056 B-]    [TP4056 OUT-] ─────────────────► [Tăng áp IN-] ──► ...
```

---

## 5. Bảng tra từng sợi dây (Chân A ↔ Chân B)

### Bo #1 — DORIS Station
| STT | Đầu dây A | Linh kiện trung gian | Đầu dây B | Ghi chú |
|---|---|---|---|---|
| 1 | `Adapter 5V 2A` | Cắm vào | `Mạch nguồn 5V cái` | Nguồn 5V trực tiếp (không UPS) |
| 2 | `Mạch 5V cái (5V+)` | Chia nhánh song song | `Bo #1 5V`, `DFPlayer VCC`, `Dải LED 5V` | **Thanh 5V chung** (chia đều hình sao) |
| 3 | `Mạch 5V cái (GND)` | Chia nhánh song song | `Bo #1 GND`, `DFPlayer GND`, `Piezo (-)`, `Dải LED GND`, `3 nút` | **Thanh GND chung** |
| 4 | `Bo #1 GPIO20` | Nối thẳng | `DFPlayer TX` (chân 3) | Giao tiếp loa |
| 5 | `Bo #1 GPIO21` | Qua **`Trở 1 kΩ`** | `DFPlayer RX` (chân 2) | Bắt buộc có trở để chống rè |
| 6 | `DFPlayer SPK_1` (chân 6) | Nối thẳng | Dây 1 của `Loa 3W` | Không phân cực |
| 7 | `DFPlayer SPK_2` (chân 8) | Nối thẳng | Dây 2 của `Loa 3W` | Không phân cực |
| 8 | `Bo #1 GPIO5` | Nối thẳng | `Còi Piezo (+)` (chân dài) | Chân `-` nối `GND chung` |
| 9 | `Bo #1 GPIO3` | Qua **`Trở 330 Ω`** | `Dải LED DIN` | Chú ý chiều mũi tên trên LED |
| 10 | `Bo #1 GPIO6` | Qua `Nút Mute` | `GND chung` | Nhấn ngắn: Tắt tiếng / Giữ 1.5s: Báo nhầm |
| 11 | `Bo #1 GPIO7` | Qua `Nút Lau nhà` | `GND chung` | Chế độ lau nhà 15 phút |
| 12 | `Bo #1 GPIO10` | Qua `Nút Test` | `GND chung` | Nhấn ngắn: Test / Giữ 4s: Reset AI |

### Bo #2 — DORIS Sensor
| STT | Đầu dây A | Linh kiện trung gian | Đầu dây B |
|---|---|---|---|
| 1 | `Pin LiPo 3.7V (+ / -)` | Qua mạch sạc `TP4056` | `Bo #2 5V` & `GND` |
| 2 | `Bo #2 GPIO3` | Qua **`Trở 10 kΩ`** | `Vít Inox A` |
| 3 | `Bo #2 GPIO0` | Nối thẳng | `Vít Inox A` *(chung điểm sau trở 10 kΩ)* |
| 4 | `Bo #2 GPIO4` | Nối thẳng | `Vít Inox B` |

### Cụm 3 — DORIS Lamp (Đèn pin rời đơn giản)
| STT | Đầu dây A | Linh kiện trung gian | Đầu dây B | Ghi chú |
|---|---|---|---|---|
| 1 | `Pin 3.7V (+)` | Qua `Công tắc ON/OFF` | `Mạch tăng áp IN+` | Đặt công tắc trước mạch tăng áp để tránh hao pin |
| 2 | `Pin 3.7V (-)` | Nối thẳng | `Mạch tăng áp IN-` | Mass pin |
| 3 | `Mạch tăng áp OUT+ (5V)` | Nối thẳng | `LED trắng (+)` | Chỉnh đúng `5.0V` trước khi hàn LED |
| 4 | `Mạch tăng áp OUT- (GND)` | Nối thẳng | `LED trắng (-)` | Nếu dùng LED trần `3V` phải thêm trở hạn dòng |
| 5 | *(Tùy chọn)* `Pin 3.7V (+ / -)` | Qua `TP4056 B+/B-` | `TP4056 OUT+/OUT-` | Cấp vào công tắc & `IN-` nếu muốn sạc qua USB-C |

---

## 6. Lưu ý an toàn bắt buộc

1. **Không cắm đồng thời 2 nguồn vào Bo #1:** Khi đã nối `Mạch 5V cái` vào chân `5V` của Bo #1, **tuyệt đối không cắm thêm cáp USB-C vào máy tính**. Muốn nạp lại code thì rút Adapter khỏi mạch 5V cái trước rồi mới cắm USB-C.
2. **Không dùng chân `3V3` của ESP32 để nuôi loa hay LED:** Dòng từ chân `3V3` không đủ, sẽ gây rè loa và làm ESP32 tự reset liên tục.
3. **Kiểm tra thông mạch trước khi cấp điện:** Dùng đồng hồ vạn năng đo giữa `Thanh 5V chung` và `Thanh GND chung` đảm bảo không bị chập (không kêu bíp) rồi mới cắm điện.
4. **An toàn cho DORIS Lamp:**
   - Đặt công tắc **TRƯỚC** mạch tăng áp để khi tắt đèn mạch không tiêu thụ dòng không tải làm cạn pin.
   - Nếu dùng mạch tăng áp có biến trở chỉnh áp (như `MT3608`), **bắt buộc đo & chỉnh `OUT+ / OUT-` về đúng `5.0V`** trước khi hàn vào LED trắng.
   - Nếu dùng bóng LED trắng `3V` rời (không phải dải LED `5V` có sẵn điện trở), phải nối tiếp điện trở hạn dòng phù hợp.
