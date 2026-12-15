# Sơ Đồ Mạch Tổng Thể & Bảng Đấu Nối Từng Chân — Dự Án DORIS

Tài liệu này tổng hợp sơ đồ đấu nối hoàn chỉnh cho toàn hệ thống **DORIS (Bản MVP — dùng 2 bo `ESP32-C3 SuperMini`)**, khớp 100% với `firmware/doris-station/config.h` và `firmware/doris-sensor/config.h`.

---

## 1. Sơ đồ khối tổng thể (3 cụm thiết bị)

```mermaid
flowchart LR
    subgraph PWR["KHỐI NGUỒN (CỤM 1)"]
        AD["Adapter 5V 2A"] -->|"5V+ (TRƯỚC UPS)"| PTC["Cầu chì PTC 1A"]
        PTC --> UPS["Mạch UPS 5V 2A"]
        BAT["Pin 18650 3.7V"] <-->|"B+ / B-"| UPS
        AD -->|"5V+ -> 10kΩ + 10kΩ (~2.5V)"| DIV["Cầu chia áp mất điện"]
    end

    subgraph ST["CỤM 1: DORIS STATION (Bo #1 - ESP32-C3)"]
        ESP1["ESP32-C3 SuperMini #1"]
        DF["DFPlayer Mini + microSD"]
        SPK["Loa 3W"]
        PZ["Còi Piezo 5V"]
        LED["Dải LED SK6812/WS2812B"]
        FL["MOSFET AO3400 + LED rọi sàn"]
        BTN["3 Nút bấm (Mute / Mop / Test)"]
    end

    subgraph SN["CỤM 2: DORIS SENSOR (Bo #2 - ESP32-C3)"]
        LIPO["Pin LiPo 3.7V + TP4056"] -->|"OUT+ / OUT-"| ESP2["ESP32-C3 SuperMini #2"]
        ESP2 <-->|"GPIO0, GPIO3(10kΩ), GPIO4"| PROBE["2 Vít Inox 316 chạm sàn"]
    end

    UPS -->|"5V + GND chung"| ESP1
    UPS -->|"5V + GND chung"| DF
    UPS -->|"5V + GND chung"| LED
    UPS -->|"5V + GND chung"| FL
    DIV -->|"GPIO1"| ESP1
    ESP1 -->|"GPIO21 -> 1kΩ -> RX"| DF
    DF -->|"TX -> GPIO20"| ESP1
    DF -->|"SPK_1, SPK_2"| SPK
    ESP1 -->|"GPIO5"| PZ
    ESP1 -->|"GPIO3 -> 330Ω -> DIN"| LED
    ESP1 -->|"GPIO4 -> Gate (kèm 10kΩ->GND)"| FL
    BTN -->|"GPIO6, GPIO7, GPIO10 -> GND"| ESP1
    ESP2 -.->|"Không dây ESP-NOW"| ESP1
```

*(Cụm 3 — **DORIS Lamp MVP**: Đèn pin mini sạc USB-C gắn nam châm hít vào vỏ trạm, không cần đấu dây mạch.)*

---

## 2. Sơ đồ đấu nối chi tiết Cụm 1 — DORIS Station (Bo #1)

```text
================================================================================
                          KHỐI NGUỒN & PHÁT HIỆN MẤT ĐIỆN
================================================================================
  [Adapter 5V 2A]
     ├── 5V+ ──┬──> [Cầu chì PTC 1A] ──> [UPS IN+]    [Pin 18650]
     │         │                         [UPS B+ ] <── (+)
     │         ▼                         [UPS B- ] <── (-)
     │     [Trở 10 kΩ]
     │         ├──> vào GPIO1 (Bo #1)    [UPS OUT+] ═══════════► THANH 5V CHUNG
     │     [Trở 10 kΩ]                   [UPS OUT-] ═══════════► THANH GND CHUNG
     │         │
     └── GND ──┴───────────────────────────────────────────────► THANH GND CHUNG

================================================================================
                       THANH NGUỒN CHUNG (TỪ ĐẦU RA UPS)
================================================================================
  THANH 5V CHUNG  ──┬──> Bo #1 (chân 5V)
                    ├──> DFPlayer Mini (chân 1: VCC)
                    ├──> Dải LED thước đo (chân 5V)
                    └──> LED trắng rọi sàn (cực +)

  THANH GND CHUNG ──┬──> Bo #1 (chân GND)
                    ├──> DFPlayer Mini (chân 7: GND)
                    ├──> Còi Piezo 5V (chân - ngắn)
                    ├──> Dải LED thước đo (chân GND)
                    ├──> MOSFET AO3400 (chân Source S) + đầu dưới Trở 10 kΩ
                    └──> 1 chân chung của cả 3 Nút bấm vật lý

================================================================================
                     ĐẤU DÂY TÍN HIỆU TỪ BO #1 (ESP32-C3)
================================================================================
                                    ┌───[ USB-C ]───┐
  Còi Piezo (+) (chân dài) ◄─────── │  5        5V  │ ◄── THANH 5V CHUNG
  Nút Mute / Báo nhầm ◄──────────── │  6        G   │ ◄── THANH GND CHUNG
  Nút Lau nhà (15p) ◄────────────── │  7       3V3  │ (bỏ trống)
  (LED trên bo - bỏ trống)          │  8         4  │ ──► Gate(G) AO3400 ──┬─[10kΩ]─► GND
  (Chân BOOT - bỏ trống)            │  9         3  │ ──[330Ω]──► DIN Dải LED
  Nút Test / Reset AI ◄──────────── │ 10         2  │ (bỏ trống)
  DFPlayer TX (chân 3) ───────────► │ 20         1  │ ◄── Điểm giữa cầu chia áp 10k+10k
  DFPlayer RX (chân 2) ◄──[1kΩ]──── │ 21         0  │ (bỏ trống)
                                    └───────────────┘

  * Riêng Loa 3W:  DFPlayer SPK_1 (chân 6) ──► Dây 1 Loa 3W
                   DFPlayer SPK_2 (chân 8) ──► Dây 2 Loa 3W
  * Riêng LED rọi sàn:  THANH 5V ──► (+) LED (-) ──► Drain(D) [AO3400] Source(S) ──► GND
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

## 4. Bảng tra từng sợi dây (Chân A ↔ Chân B)

### Bo #1 — DORIS Station
| STT | Đầu dây A | Linh kiện trung gian | Đầu dây B | Ghi chú |
|---|---|---|---|---|
| 1 | `Adapter 5V+` | Qua `Cầu chì PTC 1A` | `UPS IN+` | Nguồn vào UPS |
| 2 | `Adapter GND` | Nối thẳng | `UPS IN-` & `GND chung` | Mass nguồn |
| 3 | `Pin 18650 (+ / -)` | Nối thẳng | `UPS B+ / B-` | **Kiểm tra kỹ cực `+ / -`** |
| 4 | `Adapter 5V+` *(trước UPS)* | Qua `Trở 10 kΩ` | Điểm giữa → `Bo #1 GPIO1` | Điểm giữa nối tiếp `Trở 10 kΩ` xuống `GND` |
| 5 | `UPS OUT+ (5V)` | Chia nhánh song song | `Bo #1 5V`, `DFPlayer VCC`, `Dải LED 5V`, `LED rọi sàn (+)` | **Thanh 5V chung** |
| 6 | `UPS OUT- (GND)` | Chia nhánh song song | `Bo #1 GND`, `DFPlayer GND`, `Piezo (-)`, `Dải LED GND`, `MOSFET S`, `3 nút` | **Thanh GND chung** |
| 7 | `Bo #1 GPIO20` | Nối thẳng | `DFPlayer TX` (chân 3) | Giao tiếp loa |
| 8 | `Bo #1 GPIO21` | Qua **`Trở 1 kΩ`** | `DFPlayer RX` (chân 2) | Bắt buộc có trở để chống rè |
| 9 | `DFPlayer SPK_1` (chân 6) | Nối thẳng | Dây 1 của `Loa 3W` | Không phân cực |
| 10 | `DFPlayer SPK_2` (chân 8) | Nối thẳng | Dây 2 của `Loa 3W` | Không phân cực |
| 11 | `Bo #1 GPIO5` | Nối thẳng | `Còi Piezo (+)` (chân dài) | Chân `-` nối `GND chung` |
| 12 | `Bo #1 GPIO3` | Qua **`Trở 330 Ω`** | `Dải LED DIN` | Chú ý chiều mũi tên trên LED |
| 13 | `Bo #1 GPIO4` | Nối thẳng | `MOSFET AO3400 Gate (G)` | Kèm `Trở 10 kΩ` từ `G` xuống `GND` |
| 14 | `LED rọi sàn (-)` | Nối thẳng | `MOSFET AO3400 Drain (D)` | Cực `+` LED nối `5V chung` |
| 15 | `Bo #1 GPIO6` | Qua `Nút Mute` | `GND chung` | Nhấn ngắn: Tắt tiếng / Giữ 1.5s: Báo nhầm |
| 16 | `Bo #1 GPIO7` | Qua `Nút Lau nhà` | `GND chung` | Chế độ lau nhà 15 phút |
| 17 | `Bo #1 GPIO10` | Qua `Nút Test` | `GND chung` | Nhấn ngắn: Test / Giữ 4s: Reset AI |

### Bo #2 — DORIS Sensor
| STT | Đầu dây A | Linh kiện trung gian | Đầu dây B |
|---|---|---|---|
| 1 | `Pin LiPo 3.7V (+ / -)` | Qua mạch sạc `TP4056` | `Bo #2 5V` & `GND` |
| 2 | `Bo #2 GPIO3` | Qua **`Trở 10 kΩ`** | `Vít Inox A` |
| 3 | `Bo #2 GPIO0` | Nối thẳng | `Vít Inox A` *(chung điểm sau trở 10 kΩ)* |
| 4 | `Bo #2 GPIO4` | Nối thẳng | `Vít Inox B` |

---

## 5. Lưu ý an toàn bắt buộc

1. **Không cắm đồng thời 2 nguồn vào Bo #1:** Khi đã nối `UPS OUT+` vào chân `5V` của Bo #1, **tuyệt đối không cắm thêm cáp USB-C vào máy tính**. Muốn nạp lại code thì ngắt nguồn UPS trước rồi mới cắm USB-C.
2. **Không dùng chân `3V3` của ESP32 để nuôi loa hay LED:** Dòng từ chân `3V3` không đủ, sẽ gây rè loa và làm ESP32 tự reset liên tục.
3. **Kiểm tra thông mạch trước khi cấp điện:** Dùng đồng hồ vạn năng đo giữa `Thanh 5V chung` và `Thanh GND chung` đảm bảo không bị chập (không kêu bíp) rồi mới cắm điện.
