# Danh Sách Thiết Bị & Linh Kiện (BOM) — Dự Án DORIS

Tài liệu này tổng hợp danh sách thiết bị, linh kiện điện tử, vật liệu vỏ và phụ kiện lắp đặt cần thiết cho một bộ sản phẩm **DORIS** (phiên bản tiêu chuẩn **DORIS Standard**), được trích xuất từ hồ sơ nghiên cứu `NGUYỄN HUỲNH NGÂN TUYẾT - HỒ SƠ NGHIÊN CỨU.pdf`.

---

## 1. Tổng quan & Ngân sách dự kiến

Hệ thống gồm **3 cụm phần cứng** (`DORIS Station`, `DORIS Lamp`, `DORIS Sensor`) và nhóm **Vỏ, Cơ khí & Lắp đặt**:
- **Ngân sách linh kiện điện tử dự kiến (DORIS Standard)**: `~650.000đ / bộ` *(chưa bao gồm vỏ, lắp ráp và bao bì)*.
- **Phiên bản DORIS Plus**: Bổ sung thêm 01 đèn pin tháo rời (`DORIS Lamp`) và 01 cảm biến (`DORIS Sensor`) thứ hai.

---

## 2. Cụm 1 — DORIS Station (Thân trạm gắn tường)

> [!NOTE]
> Mục 2–4 bên dưới ghi lại cấu hình lý thuyết trích từ hồ sơ PDF gốc. **Cấu hình mạch thực tế đang lắp** (Station dùng nguồn `5V` trực tiếp qua `1 mạch 5V cái`, bỏ UPS và LED rọi sàn; Lamp dùng `Pin 3.7V + Mạch tăng áp + LED trắng`) được cập nhật tại **Mục 6** và [`docs/SO_DO_MACH_TONG_THE.md`](SO_DO_MACH_TONG_THE.md).

| Nhóm | Thiết bị / Linh kiện | SL dự kiến | Vai trò & Thông số chính |
|---|---|---|---|
| **Xử lý & Kết nối** | Vi điều khiển `ESP32` (hoặc `ESP32-C3`) | 1 | Bộ xử lý trung tâm: máy trạng thái 4 mức, Wi-Fi (Open-Meteo, Telegram, Web App), watchdog phần cứng |
| **Nguồn & Bảo vệ** | Adapter nguồn rời `5V 2A` (hợp quy) | 1 | Cấp nguồn đầu vào an toàn (tuyệt đối không đưa điện 220V vào trong vỏ mạch) |
| **Nguồn & Bảo vệ** | Cầu chì tự phục hồi `PTC 1A` | 1 | Bảo vệ quá dòng đầu vào 5V |
| **Nguồn & Bảo vệ** | Mạch sạc & bảo vệ pin `TP4056 + DW01` | 1 cụm | Sạc và bảo vệ quá sạc / quá xả / ngắn mạch cho khối pin |
| **Nguồn & Bảo vệ** | Pin Li-ion `18650` + khay/đế pin | 4 cell | Mắc song song (`~44 Wh`), duy trì `≥ 8 giờ` còi liên tục hoặc `~16 giờ` chiếu sáng trực đêm |
| **Nguồn & Bảo vệ** | MOSFET `AO3401` + Diode Schottky `SS34` | 1 cụm | Tự động chuyển nguồn adapter ↔ pin không gián đoạn khi mất điện |
| **Nguồn & Bảo vệ** | IC ổn áp `LDO 3,3V` | 1 | Cấp nguồn `3,3V` ổn định cho ESP32 |
| **Nguồn & Bảo vệ** | Mạch chia áp (điện trở) | 1 cụm | Phát hiện trạng thái có / mất điện lưới |
| **Sạc đèn pin** | Công tắc VBUS (`AO3401` + `PTC 0,5A`) + Đầu cắm `USB-C` nổi (`±0,5 mm`) | 1 cụm | Cấp nguồn 5V sạc đèn pin; tự ngắt khi rút đèn hoặc ở mức báo động 3 |
| **Hiển thị** | Dải LED `SK6812 RGBW` | 1 dải | Đèn ngủ vàng ấm (`2700–3000K`) và cột sáng báo 4 mức cảnh báo |
| **Hiển thị** | Cụm LED trắng rọi sàn | 1 cụm | Chiếu sáng khu vực sàn khi kích hoạt Mức 3 (nước dâng) |
| **Âm thanh** | Module `DFPlayer Mini` + Thẻ nhớ `microSD` | 1 bộ | Lưu trữ và phát file giọng nói tiếng Việt, checklist xử lý |
| **Âm thanh** | Loa `3W` | 1 | Phát giọng nói hướng dẫn & cảnh báo |
| **Âm thanh** | Còi `Piezo` | 1 | Âm thanh báo động dự phòng khi khẩn cấp (Mức 3) |
| **Cảm biến & Nút** | Cảm biến `Hall` | 1 | Nhận biết đèn pin đang gắn trên trạm hay đã rút ra |
| **Cảm biến & Nút** | Nút nhấn vật lý | 3 | `Tắt tiếng / Báo nhầm`, `Lau nhà`, `Test` |

---

## 3. Cụm 2 — DORIS Lamp (Đèn pin tháo rời, Ø27 × 231 mm)

| Nhóm | Thiết bị / Linh kiện | SL dự kiến | Vai trò & Thông số chính |
|---|---|---|---|
| **Xử lý** | Vi điều khiển `ATtiny85` | 1 | Điều khiển PWM độ sáng và logic tự bật sáng mạnh khi rút khỏi trạm / mất 5V |
| **Nguồn & Sạc** | Pin Li-ion `18650` | 1 cell | Nguồn riêng của đèn pin, tách biệt hoàn toàn với pin thân trạm |
| **Nguồn & Sạc** | Mạch sạc & bảo vệ `TP4056 + DW01` | 1 cụm | Quản lý sạc và bảo vệ cell pin 18650 trong đèn |
| **Nguồn & Sạc** | Cổng `USB-C cái` (`~9 × 3,3 mm`) + Điện trở `CC 5,1 kΩ` (2 con) | 1 cụm | Nhận sạc `5V` từ thân trạm hoặc cáp Type-C ngoài khi mang đi xa |
| **Cảm biến nguồn** | Mạch chia áp (điện trở) | 1 cụm | Phát hiện mất `5V` (rút đèn hoặc mất điện) để tự chuyển sang sáng mạnh |
| **Lái LED & Quang học** | MOSFET `AO3400` + IC ổn dòng `AMC7135` (3 con) | 1 cụm | Điều khiển dòng ổn định cho LED công suất |
| **Lái LED & Quang học** | Bóng LED trắng ấm + Thấu kính hội tụ | 1 bộ | Tạo chùm sáng trắng rọi xa khi di chuyển trong đêm / mất điện |
| **Điều khiển** | Nút nguồn + LED báo dung lượng pin | 1 cụm | Bật/tắt thủ công và theo dõi mức pin còn lại |

---

## 4. Cụm 3 — DORIS Sensor (Cảm biến ngập không dây, Ø60 × 18 mm)

| Nhóm | Thiết bị / Linh kiện | SL dự kiến | Vai trò & Thông số chính |
|---|---|---|---|
| **Mạch & Truyền tin** | Mạch PCB + MCU siêu tiết kiệm điện + Anten RF | 1 cụm | Truyền tín hiệu ướt/khô và heartbeat định kỳ tầm `10–15 m` qua 1–2 tường *(hoặc dùng cảm biến thương mại tương đương dùng pin CR2477 như Sonoff SNZB-05 khi làm mẫu thử)* |
| **Nguồn** | Pin cúc áo `CR2477` + Đế pin | 1 bộ | Nguồn nuôi cảm biến, thời lượng dự kiến `≥ 2 năm` |
| **Đầu dò** | Điện cực `Inox 316 (A4)` | 2 | Đặt sát đáy tiếp xúc sàn, chống ăn mòn trong môi trường nước bẩn/ngập |
| **Chống nước** | Gioăng `silicone` | 1 vòng | Làm kín thân vỏ cảm biến, hướng đến chuẩn chống nước `IP67` |

---

## 5. Vỏ hộp, Cơ khí & Phụ kiện lắp đặt

- **Vật liệu vỏ mẫu thử (Prototype)**:
  - Nhựa in 3D `PETG`: thân trạm, vỏ đèn pin, hộp cảm biến, tấm gá.
  - Ống `acrylic` / `PC` trắng sữa (vân mây): khuếch tán sáng cho cột đèn báo mức.
- **Vật liệu vỏ sản xuất hàng loạt**:
  - Nhựa ép phun `PC-ABS` (thân trạm và vỏ đèn), `PC` khuếch tán sáng, `ABS` (vỏ cảm biến).
- **Cơ cấu liên kết & định vị**:
  - Nam châm giữ đèn pin (`2 cụm` — chịu lực giữ, không để chân USB-C chịu lực).
  - Vít `inox` + `tán đồng cấy nóng` (hạn chế dùng keo dán để dễ tháo lắp, sửa chữa và tái chế).
- **Phụ kiện lắp đặt lên tường**:
  - Tấm gá trượt cài (`french cleat`).
  - `2 vít + tắc kê 6 mm` (dùng cho tường vữa thô, tường nồm ẩm).
  - Băng keo `3M VHB` + cồn `IPA` lau bề mặt *(chỉ dùng cho bề mặt gạch men hoặc tường sơn khô)*.

---

## 6. Phương án làm mô hình bảo vệ đồ án (Thực dụng & Tiết kiệm)

Để làm mô hình demo chạy đủ kịch bản (4 mức màu đèn, phát giọng nói/còi, báo ngập không dây, rút điện vẫn chạy) mà không phải hàn mạch SMD phức tạp, có thể tách linh kiện thành 2 nhóm dưới đây:

### 6.1. Nhóm Must-have (MVP để demo đủ 4 mức cảnh báo + pin dự phòng)

| Thiết bị / Linh kiện | Giá mới (VNĐ) | Giá cũ / Tháo máy | Giải pháp thay thế & Lưu ý thực tế |
|---|---|---|---|
| **Vi điều khiển `ESP32` / `ESP32-C3 SuperMini`** | `60.000 – 126.000` | `35.000 – 70.000` | Dùng `ESP32-C3 SuperMini` rất gọn, dễ nhét vừa hộp gá `58×27×124 mm`. **Không hạ xuống ESP8266** để đồng bộ giao tiếp `ESP-NOW` ổn định với Sensor. |
| **LED `SK6812 RGBW`** (dải sáng thước đo) | `~180.000 – 250.000/m` | `~80.000` (cắt dây thừa) | Thay bằng `LED dây WS2812B 60 LED/m` (`~170.000đ/m`) hoặc thanh LED `WS2812` (`~35.000đ/thanh`), pha màu vàng ấm bằng code + thêm **điện trở `330Ω`** nối tiếp chân Data. *(Lưu ý: tránh mua nhầm chip `SK6812 RGB` 3 màu).* |
| **`DFPlayer Mini` + Thẻ nhớ `microSD`** | `33.000` + thẻ `~50.000` | `15.000 – 30.000` (thẻ cũ) | Nuôi nguồn `5V` ổn định và gắn **điện trở `1 kΩ`** trên đường `TX (ESP32) → RX (DFPlayer)` để tránh rè loa. |
| **Loa mini `3W` + Còi `Piezo 5V`** | Loa `16.000 – 18.000`<br>Còi `3.000 – 16.000` | `0 – 10.000` (tháo loa/đồ chơi) | Có thể dùng chung loa `3W` phát cả file còi hú MP3 để bỏ bớt còi Piezo nếu thiếu chỗ trong vỏ. |
| **Nguồn `5V` trực tiếp Station** (`Adapter 5V 2A` + **`1 mạch nguồn 5V cái`**) | Adapter `40.000 – 55.000`<br>Mạch 5V cái `~10.000` | Củ sạc cũ `0 – 20.000` | Cấp nguồn `5V` trực tiếp từ Adapter qua **1 mạch 5V cái** (USB-C cái hoặc jack DC cái 5V), rồi chia đều song song (hình sao) `5V` và `GND` cho `ESP32`, `DFPlayer` và `Dải LED` *(đã bỏ mạch UPS, bỏ pin 18650 và cầu chia áp trên Station)*. |
| **Cụm `DORIS Lamp` (Đèn pin rời đơn giản)** | Pin `35.000 – 70.000`<br>Tăng áp `~15.000`<br>LED trắng `~10.000 – 20.000`<br>Công tắc `~5.000` | Tận dụng pin/LED cũ `~15.000 – 30.000` | **Pin `3.7V`** (`18650` / LiPo) → **Công tắc ON/OFF** → **Mạch tăng áp `3.7V → 5V`** (`MT3608` / boost 5V) → **LED trắng `5V` (LED rọi sàn)** + nam châm giữ *(tùy chọn thêm mạch sạc `TP4056 ~10.000đ` nếu muốn sạc trực tiếp trong vỏ)*. |
| **Cụm `DORIS Sensor` (không dây DIY)** | `ESP32-C3` (`~60.000`) + **Pin LiPo dẹt nhỏ** `3.7V 300–500mAh` + mạch sạc (`~25.000 – 40.000`) + 2 vít inox (`~5.000`) | `~50.000` (tận dụng linh kiện cũ) | Giao tiếp `ESP-NOW` (không cần Wi-Fi). **Bắt buộc dùng pin LiPo dẹt nhỏ** vì cell `18650` dài `65 mm` không nhét lọt vỏ `Ø60×18 mm`. Code cấp xung ngắn khi đọc 2 vít inox để chống điện phân. |
| **Vỏ in 3D `PETG` + Ống tán sáng + 3 nút bấm** | In 3D `~180.000 – 350.000/bộ`<br>Nút bấm `~5.000` | Ống đèn tuýp LED T8 nhựa mờ cũ `0 – 20.000` | Thay ống mica trắng sữa đắt tiền bằng **ống vỏ đèn tuýp LED T8 nhựa mờ cũ** hoặc in 3D `PETG` trắng sữa chế độ `vase mode`. |

### 6.2. Nhóm Nice-to-have (Tăng điểm hoàn thiện công nghiệp)

| Thiết bị / Linh kiện | Giá mới (VNĐ) | Giá cũ / Tháo máy | Giải pháp thay thế thực dụng |
|---|---|---|---|
| **Nâng cấp `DORIS Lamp` Bản Full** (`ATtiny85 + TP4056 + 1×18650 + AO3400 + 3×AMC7135`) | `~105.000 – 110.000` | `~40.000 – 60.000` (ruột đèn cũ) | Tùy chọn nâng cấp nếu muốn đèn pin tự động bật sáng khi rút khỏi trạm hoặc khi mất điện 5V (bản đơn giản dùng công tắc tay đã đủ demo). |
| **Cảm biến `Hall A3144` + Nam châm Neodymium + Dock `USB-C` nổi** | `~45.000` | Không đáng kể | Có thể chỉ gắn nam châm giữ đèn pin cho đúng tạo dáng, sạc đèn bằng dây USB-C rời. Nếu dùng `A3144`, nhớ thử đúng chiều cực nam châm (unipolar) và bật `INPUT_PULLUP`. |
| **Cảm biến nước thương mại `IP67` (`Sonoff SNZB-05P` / `Tuya`)** | `~299.000` + pin `CR2477` (`46.000 – 85.000`) | `120.000 – 180.000` | **Không khuyến nghị** cho bản demo vì bị khóa hệ sinh thái (cần app riêng/Zigbee Hub), khó tích hợp trực tiếp vào ESP32. Dùng bản DIY + keo silicone bịt kín mép là đủ demo trong khay nước. |
| **Tán đồng cấy nóng, vít inox 316, băng keo `3M VHB`** | `~60.000 – 100.000` | Không áp dụng | Với mẫu demo duy nhất, có thể dùng vít tự khoan nhựa `M3` thường + keo nến/keo AB cố định mạch bên trong. |

### 6.3. Tổng dự trù kinh phí cho mô hình sinh viên

- **Bản MVP mua mới hoàn toàn** *(dùng nguồn 5V trực tiếp + Lamp pin/tăng áp)*: **`480.000 – 680.000 VNĐ`** *(trong đó tiền in 3D vỏ chiếm khoảng `200.000 – 350.000đ`)*.
- **Bản MVP tận dụng đồ cũ / tháo máy** *(pin 18650 tháo khối, củ sạc ĐT cũ, thẻ nhớ cũ, loa cũ, ống đèn tuýp hỏng)*: **`300.000 – 450.000 VNĐ`**.
- **Bản Full** *(thêm `ATtiny85` tự động cho đèn pin + Hall + phụ kiện hoàn thiện)*: cộng thêm **`100.000 – 180.000 VNĐ`**.

---

## 7. Lưu ý kỹ thuật khi đặt mua & lắp ráp

1. **Thống nhất chuẩn USB-C**: Hồ sơ đã loại bỏ pogo pin và lẫy/ray trượt cũ; lực giữ đèn pin do nam châm + hốc vát mép đảm nhận, cổng USB-C chỉ truyền điện.
2. **Chốt giao thức không dây**: Thống nhất dùng `ESP-NOW` (hoặc BLE/Sub-GHz RF) giữa `DORIS Station` và `DORIS Sensor` với phần cứng đồng bộ `ESP32` / `ESP32-C3`.
3. **Chống điện phân đầu dò**: Mạch đọc 2 điện cực `Inox 316` (hoặc 2 vít inox bản demo) cần cấp xung ngắn/đảo cực từ GPIO để tránh điện phân và trôi giá trị đo.
4. **Phiên bản DORIS Plus**: Nếu lắp cho nhà nhiều cửa/nhiều điểm trũng, cần chuẩn bị thêm 01 bộ `DORIS Sensor` thứ hai.
