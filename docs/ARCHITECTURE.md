# Kiến Trúc Hệ Thống DORIS (Next.js Unified API + ESP32 AI Local)

Tài liệu này mô tả kiến trúc tổng thể của hệ thống **DORIS** (Trạm đèn sinh hoạt tích hợp cảnh báo nước ngập và chiếu sáng dự phòng), triển khai hợp nhất trên **Next.js (Vercel)** kết hợp **AI/Machine Learning cục bộ trên ESP32**, phục vụ cả vận hành thực tế lẫn trình diễn cho hội đồng chấm đồ án.

---

## 1. Tổng quan & Nguyên lý hoạt động

Hệ thống vận hành theo 3 nguyên tắc cốt lõi:

1. **Mọi dữ liệu môi trường đều đi qua Web Next.js**: Nguồn dữ liệu thật (**Open-Meteo API** và **CSV Triều Phú An**) được tổng hợp tại Next.js API. **DORIS Station (ESP32)** gọi HTTP/HTTPS API định kỳ tới Next.js để lấy dữ liệu môi trường và **hoàn toàn không biết đó là dữ liệu thật hay dữ liệu giả lập từ Web** (cùng một định dạng JSON, không gắn cờ phân biệt).
2. **AI Local chạy trực tiếp trên ESP32**: ESP32 không nhận lệnh bật/tắt màu đèn từ Web. Thay vào đó, nó tự chạy mô hình Machine Learning đơn giản (Logistic Regression / cây quyết định nhẹ) ngay trên vi điều khiển, kết hợp lưu lịch sử ngập vào Flash/NVS để tự học và dự đoán nguy cơ ngập theo từng ngôi nhà.
3. **Chế độ Test kích hoạt trên đèn (`Test Mode`)**:
   - **Bình thường (`test_mode = false`)**: Đèn chỉ đọc dữ liệu từ **DORIS Sensor thật** qua `ESP-NOW`.
   - **Khi bật chế độ Test trên đèn (`test_mode = true`)**: Đèn ngắt đọc cảm biến thật và chuyển sang đọc dữ liệu cảm biến giả lập (`virtual_sensor`) gửi từ Web để demo kịch bản nước tràn vào nhà mà không cần đổ nước.

```mermaid
flowchart LR
    OpenMeteo["Open-Meteo API"] -->|"Mưa theo giờ"| Web["Next.js Web App & API (Vercel)"]
    TideCSV["CSV Triều Phú An"] -->|"Mực triều"| Web
    Web <-->|"HTTPS Polling (GET /api/device/env · POST /api/device/telemetry)"| Station["DORIS Station (ESP32 + AI Local)"]
    Sensor["DORIS Sensor (ESP-NOW)"] -->|"Cảm biến thật (khi Test = OFF)"| Station
    Station -.->|"Nam châm giữ"| Lamp["DORIS Lamp (Pin + Tăng áp 5V + LED trắng)"]
```

---

## 2. Cấu trúc thư mục dự án (Monorepo đề xuất)

```text
doris/
├── web/                        # Next.js App Router (Giao diện Web Demo 3D + API Routes cho ESP32)
├── firmware/
│   ├── doris-station/          # Firmware thân trạm DORIS Station (ESP32 / ESP32-C3 + AI Local)
│   ├── doris-sensor/           # Firmware cảm biến không dây DORIS Sensor (ESP32-C3, ESP-NOW)
│   ├── doris-lamp/             # Firmware tùy chọn cho bản Full ATtiny85 (bản MVP thuần phần cứng)
│   ├── audio/                  # Script tạo file MP3 giọng nói & còi cho DFPlayer Mini
│   └── tests/                  # Bộ kiểm thử tự động C++ cho logic Station & Sensor
├── docs/
│   ├── ARCHITECTURE.md         # Tài liệu kiến trúc hệ thống (file này)
│   ├── DANH_SACH_THIET_BI.md   # Danh sách linh kiện & phương án làm mô hình
│   ├── HUONG_DAN_LAP_MACH.md   # Hướng dẫn lắp mạch chi tiết từng chân GPIO
│   ├── HUONG_DAN_NAP_CODE.md   # Hướng dẫn deploy Web, nạp code & nghiệm thu
│   ├── PROGRESS.md             # Tiến trình công việc đang dở dang của agent
│   └── ...                     # Hồ sơ nghiên cứu PDF
└── AGENTS.md                   # Quy tắc làm việc trong workspace
```

---

## 3. Kiến trúc từng thành phần

### 3.1. Next.js Web App & API (`web/` — deploy duy nhất trên Vercel)
Không cần server ngoài: tận dụng **Next.js App Router** vừa làm giao diện điều khiển cho thầy cô, vừa cung cấp REST API cho ESP32.

- **Giao diện Web Demo & Quản lý**:
  - **Chọn nguồn dữ liệu môi trường**: chuyển đổi giữa `Dữ liệu thật` (Open-Meteo + CSV Phú An) và `Giả lập trên Web` (ESP32 không hề hay biết sự chuyển đổi này).
  - **Bảng điều khiển thông số**: thanh trượt **Lượng mưa** (`0 – 100 mm/h`), **Mực triều Phú An** (`0.0 – 2.0 m`), công tắc **Cảm biến giả lập** (`Khô` / `Ướt`), **Thời gian ướt** / **Hệ số tua nhanh (`time_scale`)** (chỉ có tác dụng khi đèn bật `Test Mode`), công tắc **Mất điện** và **Lỗi cảm biến**.
  - **Kịch bản nhanh (Demo Presets)**: *Bình thường (Mức 0)*, *Dự báo mưa + triều cao (Mức 1)*, *Lau nhà chống báo giả*, *Nước vào nhà (Mức 2)*, *Nước dâng + Mất điện (Mức 3)*, *Lỗi cảm biến*.
  - **Giám sát phần cứng**: cột đèn DORIS ảo đồng bộ theo `telemetry` từ ESP32 (Web poll mỗi `1–2 giây`), hiển thị trạng thái `Test Mode` trên đèn, xác suất ngập từ AI Local (`ai_flood_prob`), badge `Connected / Offline`, các nút *Tắt tiếng*, *Lau nhà (15p)*, *Báo nhầm*, *Test*.
- **Next.js API Routes (`app/api/`)**:
  - `GET /api/device/env`: trả về dữ liệu môi trường chuẩn (Server tự chọn dữ liệu thật hoặc giả lập) + khối `virtual_sensor` (để ESP32 dùng khi bật `Test Mode`) + `pending_commands`.
  - `POST /api/device/telemetry`: nhận trạng thái hoạt động, xác suất AI local và trạng thái `test_mode` từ ESP32.
  - `GET / POST /api/demo/state`: Web UI đọc/ghi thông số giả lập và lệnh điều khiển.
- **Lưu trữ trạng thái trên Vercel Serverless**:
  - Vì Serverless Functions không giữ RAM lâu dài giữa các lần cold start, sử dụng **Upstash Redis / Vercel KV** (gói miễn phí) để lưu `DemoState` và `DeviceTelemetry` (khi chạy local có thể fallback sang RAM/file JSON).

### 3.2. Phần cứng & Firmware (`firmware/`)
- **DORIS Station (`ESP32-C3` / `ESP32`)**:
  - **Nguồn 5V trực tiếp**: Lấy từ Adapter `5V 2A` đi qua `1 mạch 5V cái` chia đều song song cho ESP32, Dải LED và DFPlayer (bản MVP đã bỏ UPS và bỏ LED rọi sàn trên thân trạm).
  - **HTTPS Polling**: gọi `GET /api/device/env` định kỳ (`2–3 giây` khi trình diễn để phản hồi nhanh; `15–60 giây` khi chạy thường) và `POST /api/device/telemetry` mỗi khi đổi trạng thái hoặc theo chu kỳ heartbeat.
  - **Chế độ Test trên đèn (`test_mode`)**: bật/tắt bằng nút vật lý `Test` trên thân đèn. Khi `test_mode = true`, mạch bỏ qua `DORIS Sensor` thật và đọc khối `virtual_sensor` từ API Next.js.
  - **AI Local (Machine Learning trên ESP32)**:
    - Chạy mô hình nhẹ (**Logistic Regression** / **Decision Tree**) ngay trên ESP32 để tính xác suất ngập `ai_flood_prob` dựa trên `rain_mm_h`, `rain_forecast_6h`, `tide_m` và xu hướng thay đổi.
    - Lưu nhật ký các lần cảm biến ướt + phản hồi từ nút *Báo nhầm* vào bộ nhớ **NVS / LittleFS** để tự hiệu chỉnh trọng số/ngưỡng cục bộ theo từng ngôi nhà.
  - **An toàn độc lập**: khi mất Wi-Fi/Internet, cảm biến thật (`ESP-NOW`) vẫn kích hoạt Mức 2 và Mức 3 tại chỗ bình thường.
- **DORIS Sensor (`ESP32-C3` DIY)**:
  - Giao tiếp không dây `ESP-NOW` với Station, cấp xung ngắn đảo cực qua GPIO để đọc 2 điện cực Inox (chống điện phân), xác nhận `3/5` mẫu trong `3 giây`, gửi trạng thái ướt/khô + pin + heartbeat định kỳ.
- **DORIS Lamp (Đèn pin tháo rời)**:
  - Hoạt động độc lập thuần phần cứng: **Pin 3.7V → Công tắc ON/OFF → Mạch tăng áp 5V → LED trắng (LED rọi sàn)**, gắn nam châm giữ trên trạm *(bản Full `ATtiny85` trong `firmware/doris-lamp/` là tùy chọn mở rộng)*.

---

## 4. Giao thức HTTP REST API & Schema JSON

Mọi giao tiếp giữa `ESP32 ↔ Next.js API` sử dụng JSON qua HTTPS, xác thực bằng header `x-device-token` (cấu hình qua biến môi trường).

### 4.1. `GET /api/device/env` (Next.js → ESP32)
```json
{
  "environment": {
    "rain_mm_h": 45.0,
    "rain_forecast_6h_mm": 62.5,
    "tide_m": 1.68,
    "tide_trend": "rising",
    "timestamp": 1765640000
  },
  "virtual_sensor": {
    "sensor_wet": true,
    "wet_duration_s": 40,
    "power_loss": false,
    "sensor_fault": false,
    "time_scale": 10
  },
  "pending_commands": [
    { "action": "mop_mode", "duration_min": 15 }
  ]
}
```
*(Lưu ý: khối `environment` không chứa cờ `demo` hay `live`, đảm bảo ESP32 xử lý dữ liệu hoàn toàn như nhau. Khối `virtual_sensor` chỉ được ESP32 sử dụng khi đèn đang bật `test_mode = true`.)*

### 4.2. `POST /api/device/telemetry` (ESP32 → Next.js)
```json
{
  "device_id": "doris-station-01",
  "alert_level": 2,
  "ai_flood_prob": 0.84,
  "test_mode": true,
  "power_outage": false,
  "sensor_fault": false,
  "mop_active": false,
  "muted": false,
  "lamp_docked": true,
  "battery_pct": 92,
  "real_sensor_wet": false,
  "uptime_s": 1240,
  "reason": "test_mode: virtual_sensor wet >= 30s"
}
```

---

## 5. Máy trạng thái (State Machine) & AI Local trên ESP32

| Mức / Trạng thái | Điều kiện kích hoạt | Ánh sáng (LED) | Âm thanh & Hành động |
|---|---|---|---|
| **0 · Bình thường** | Không có nước, `ai_flood_prob` thấp | Vàng ấm (`2700–3000K`) | Im lặng; đèn pin sạc trên trạm |
| **1 · Chuẩn bị** | AI Local dự báo nguy cơ ngập cao (~6h trước) | Xanh dương gợn sóng | Loa nhắc 1 lần: *"Tối nay có nguy cơ ngập, hãy kê đồ lên cao."* |
| **2 · Nước vào nhà** | Cảm biến (thật hoặc `virtual_sensor` khi Test) ướt `≥ 30s` | Cam dâng theo cột | Bíp ngắn + *"Nước đang vào nhà."* (bấm tắt tiếng được) |
| **3 · Nước dâng** | Ướt `≥ 10 phút` + mưa/triều vẫn lên | Đỏ nháy | Còi hú + *"Nước đang dâng. Đừng chạm ổ cắm."* + bật `DORIS Lamp` rọi sàn |
| **Mất điện** | Giả lập trên Web (`Test Mode`) | Giữ màu mức hiện tại | Loa đọc checklist; `DORIS Lamp` (pin + tăng áp) chiếu sáng độc lập |
| **Lỗi cảm biến** | Mất heartbeat hoặc pin yếu | Trắng nháy chậm | Nói *"Cảm biến bị lỗi."* (không bao giờ báo "an toàn") |

**Nguyên tắc bất biến:**
1. Dự báo của AI Local (Mức 1) chỉ bổ sung cảnh báo sớm, **không bao giờ** hạ hoặc chặn cảnh báo từ cảm biến.
2. Khi mất mạng Internet, cảm biến thật (`ESP-NOW`) vẫn kích hoạt Mức 2 và Mức 3 tại chỗ đầy đủ.
3. Ở Mức 3, còi báo động luôn hú vì an toàn (bỏ qua chế độ Im lặng và Lau nhà).

### 5.1. Cơ chế AI Local & Tự học theo khu vực *(Giai đoạn mở rộng — chưa demo vội)*
> **Phạm vi bản demo đầu tiên:** ESP32 chạy mô hình **trọng số cố định (Base Model)** hoặc luật ngưỡng đơn giản để tính `ai_flood_prob`. Cơ chế tự học trực tuyến dưới đây là **tính năng mở rộng** cho giai đoạn hoàn thiện sản phẩm.

- **Mô hình nhẹ trên ESP32 (Online Logistic Regression)**:
  - Chuẩn hóa 4 đặc trưng đầu vào về `[0, 1]`: $x_1$ (`rain_mm_h`), $x_2$ (`rain_forecast_6h_mm`), $x_3$ (`tide_m`), $x_4$ (`tide_trend`: `1` nếu triều đang lên, `0` nếu đang rút — tính từ $\Delta h = h(t + 1\text{h}) - h(t)$ trong bảng CSV triều Phú An hoặc dựa vào mốc chân triều → đỉnh triều).
  - Tính xác suất ngập cục bộ: $z = w_0 + w_1 x_1 + w_2 x_2 + w_3 x_3 + w_4 x_4$, $\hat{y} = P(\text{ngập}) = \frac{1}{1 + e^{-z}}$. Khi $\hat{y} \ge 0.65$ → kích hoạt **Mức 1**.
  - Toàn bộ mô hình chỉ gồm 5 số `float` ($w_0 \dots w_4$) lưu trong bộ nhớ **NVS** của ESP32.
- **Tự gắn nhãn & cập nhật theo từng nhà**:
  - $y = 1$: cảm biến thật (`DORIS Sensor`) ướt liên tục $\ge 30\text{s}$ và không bấm *Lau nhà* / *Báo nhầm*.
  - $y = 0$: đã báo Mức 1 nhưng 6 giờ sau vẫn khô, hoặc người dùng bấm *Báo nhầm*.
  - Cập nhật trọng số bằng 1 bước SGD: $w_i \leftarrow w_i + \eta (y - \hat{y}) x_i$ ($\eta \approx 0.05$), kèm hàng rào an toàn: kẹp $w_1, w_2, w_3 \ge 0$, **không** tự học khi đang bật `Test Mode`, và có nút *Reset AI* khi chuyển nhà.

---

## 6. Lưu ý vận hành trên Vercel cho buổi bảo vệ đồ án

- **Mạng dự phòng**: Cấu hình sẵn trên ESP32 nhiều Wi-Fi (Wi-Fi phòng chấm + **Hotspot 4G từ điện thoại**) để tránh rủi ro Wi-Fi trường yếu.
- **Chu kỳ Polling**: Đặt `2–3 giây` khi trình diễn để độ trễ thao tác trên Web gần như tức thời (~2s) mà vẫn nhẹ cho Vercel Serverless.
- **Bảo mật cấu hình**: Lưu URL, `device_token`, `UPSTASH_REDIS_REST_URL` trong `.env` (chỉ commit `.env.example` vào repo).

---

## 7. Lộ trình triển khai

1. **Phase 1 — Next.js Web Demo & API (`web/`)**: Khởi tạo Next.js App Router, giao diện chỉnh thông số + kịch bản nhanh + cột đèn ảo, và các API Routes (`/api/device/env`, `/api/device/telemetry`, `/api/demo/state`).
2. **Phase 2 — Firmware DORIS Station (`firmware/doris-station/`)**: Lập trình ESP32 gọi HTTPS Polling, chạy AI Local (Logistic Regression + lưu NVS), nút `Test Mode` chuyển nguồn cảm biến, và điều khiển LED/âm thanh.
3. **Phase 3 — Firmware DORIS Sensor (`firmware/doris-sensor/`)**: Lập trình `ESP-NOW` gửi trạng thái cảm biến thật, kiểm thử chống báo giả và mất điện.
4. **Phase 4 — Deploy & Kiểm thử End-to-End**: Deploy `web/` lên Vercel (kết nối Upstash Redis), diễn tập đầy đủ kịch bản chấm đồ án trên phần cứng thật.
