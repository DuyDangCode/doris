# DORIS — Trạm Đèn Sinh Hoạt Tích Hợp AI Cảnh Báo Nước Ngập & Chiếu Sáng Dự Phòng

> **"Biết trước 6 tiếng, báo ngay khi nước vào — 360 ngày là đèn trang trí, ngày mưa ngập là trạm bảo vệ."**

## Bắt đầu nhanh & Bản đồ mã nguồn

| Thành phần | Đường dẫn | Mô tả |
|---|---|---|
| **Quy trình từ A–Z (Người mới)** | [`docs/QUY_TRINH_THUC_HIEN_TU_A_DEN_Z.md`](docs/QUY_TRINH_THUC_HIEN_TU_A_DEN_Z.md) | **Bắt đầu từ đây:** từng bước chi tiết + lỗi sai + kết quả đầu ra |
| **Web Demo 3D & API** | [`web/`](web/) | Next.js App Router + Three.js 3D + REST API cho ESP32 |
| **Firmware Trạm đèn** | [`firmware/doris-station/`](firmware/doris-station/) | ESP32-C3 / ESP32: AI Local, LED, DFPlayer, ESP-NOW, HTTP Polling |
| **Firmware Cảm biến** | [`firmware/doris-sensor/`](firmware/doris-sensor/) | ESP32-C3: Xung đảo cực chống điện phân, bỏ phiếu 3/5, ESP-NOW |
| **Firmware Đèn pin** | [`firmware/doris-lamp/`](firmware/doris-lamp/) | ATtiny85: Đèn pin tháo rời tự bật sáng khi rút trạm / mất điện |
| **Âm thanh DFPlayer** | [`firmware/audio/`](firmware/audio/) | Script tạo 6 file MP3 giọng nói tiếng Việt & còi hú |
| **Hướng dẫn lắp mạch** | [`docs/HUONG_DAN_LAP_MACH.md`](docs/HUONG_DAN_LAP_MACH.md) | Sơ đồ đấu nối chi tiết, bảng chân GPIO & kiểm tra an toàn |
| **Hướng dẫn đẩy code** | [`docs/HUONG_DAN_NAP_CODE.md`](docs/HUONG_DAN_NAP_CODE.md) | Hướng dẫn deploy Vercel, nạp Arduino IDE/PlatformIO & nghiệm thu |
| **Kiến trúc & BOM** | [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md) · [`docs/DANH_SACH_THIET_BI.md`](docs/DANH_SACH_THIET_BI.md) | Kiến trúc hệ thống & danh sách linh kiện |

---

## 1. Thông tin đồ án

| Hạng mục | Chi tiết |
|---|---|
| **Tên đề tài** | Thiết kế trạm đèn sinh hoạt tích hợp cảnh báo nước ngập và chiếu sáng dự phòng cho hộ gia đình tầng trệt *(Đồ án Tổng hợp)* |
| **Đơn vị** | Trường Đại học Kiến trúc TP.HCM — Khoa Mỹ thuật Công nghiệp |
| **Sinh viên thực hiện** | Nguyễn Huỳnh Ngân Tuyết — MSSV: `23540200679` — Lớp: `MT23CN` |
| **Giảng viên hướng dẫn** | Nguyễn Thị Ngọc Ánh |
| **Tài liệu nghiên cứu gốc** | `NGUYỄN HUỲNH NGÂN TUYẾT - HỒ SƠ NGHIÊN CỨU.pdf` (45 trang) |

---

## 2. Bối cảnh & Vấn đề giải quyết

Ngập lụt đô thị tại Việt Nam ngày càng mang tính hệ thống dưới tác động đồng thời của mưa cực đoan, triều cường, sụt lún nền đất và hạ tầng thoát nước quá tải (riêng TP.HCM ghi nhận **159 điểm ngập**, trong đó **57 điểm ngập sâu trên 30 cm**, cùng **122 điểm có nguy cơ ngập** do mưa và triều cường).

Trong đó, **hộ gia đình, sinh viên và người thuê trọ ở tầng trệt** là nhóm chịu rủi ro trực tiếp nhất nhưng ít được hỗ trợ về cảnh báo sớm và chiếu sáng dự phòng:
- Nước thường dâng bất ngờ vào chiều tối, rạng sáng hoặc lúc đang ngủ/vắng nhà, đi kèm **mất điện lưới đột ngột** và mất kết nối mạng.
- Kết quả khảo sát người dùng (`n = 29`) cho thấy **62,1%** từng bị ngập trong nhà (**34,5%** từng ngập khi đang ngủ). Ba khó khăn lớn nhất gồm:
  1. **Không phát hiện kịp thời** (`83,3%`)
  2. **Lo ngại chập điện, điện giật** (`77,8%`)
  3. **Không kịp di chuyển đồ đạc** (`72,2%`)

**DORIS** được thiết kế như một thiết bị sinh hoạt hằng ngày (đèn ngủ/đèn trang trí dịu mắt), nhưng tự động chuyển thành trạm cảnh báo ngập trực quan tại chỗ và nguồn sáng dự phòng an toàn khi có nguy cơ hoặc sự cố ngập nước.

---

## 3. Kiến trúc hệ sinh thái DORIS

Hệ thống gồm **4 thành phần** phối hợp khép kín:

### 3.1. DORIS Station (Thân trạm gắn tường)
- **Vị trí lắp đặt**: Treo tường ở độ cao **≥ 1,2 m** tính từ sàn (hoặc cao hơn vết ngập cao nhất từng có **+ 0,3 m**), dọc lối đi từ phòng ngủ ra cửa.
- **Kích thước tham khảo**: Cao tổng thể **~358,5 mm**, đế tròn **Ø124 mm**, ống tán sáng oval **40 × 26 × 306 mm**.
- **Phần cứng chính**:
  - Vi điều khiển trung tâm **ESP32** (hồ sơ đề xuất ESP32 / ESP32-C3) tích hợp Wi-Fi và watchdog phần cứng tự khởi động lại khi treo.
  - Dải LED **SK6812 RGBW** hiển thị ánh sáng sinh hoạt và 4 mức cảnh báo theo kiểu "thước đo".
  - **DFPlayer Mini + loa 3W** phát giọng nói tiếng Việt + **còi Piezo** dự phòng.
  - Đèn trắng rọi sàn, cảm biến **Hall** nhận biết đèn pin đang gắn hay đã rút.
  - **3 nút bấm vật lý**: `Tắt tiếng / Báo nhầm`, `Lau nhà`, `Test`.
  - **Khối pin dự phòng 4×18650** (~44 Wh): duy trì **≥ 8 giờ** còi liên tục hoặc **~16 giờ** chiếu sáng trực đêm khi mất điện.

### 3.2. DORIS Lamp (Đèn pin tháo rời)
- **Kích thước**: **Ø27 × 231 mm**.
- **Cơ chế gắn/tháo**: Nam châm định vị + hốc vát mép chịu lực giữ; cổng **USB-C** nổi `±0,5 mm` chỉ truyền điện (không chịu lực cơ học), thao tác rút một tay với lực rút mục tiêu **≤ 20 N**.
- **Phần cứng & hoạt động**: Dùng vi điều khiển **ATtiny85**, pin riêng **1×18650** + mạch sạc TP4056/DW01.
  - *Khi cắm vào trạm*: Nhận 5V từ trạm, tự động sạc pin và sáng dịu làm đèn ngủ.
  - *Khi rút ra, mất điện lưới hoặc ở mức báo động 3*: Tự động bật sáng mạnh để cầm tay di chuyển/sơ tán đồ đạc (hoạt động độc lập ngay cả khi ESP32 treo).

### 3.3. DORIS Sensor (Cảm biến ngập không dây)
- **Kích thước**: **Ø60 × 18 mm**, đặt sát sàn tại ngưỡng cửa hoặc cạnh ống thoát sàn.
- **Cấu tạo**: Vỏ **ABS** kết hợp gioăng **silicone** hướng đến chuẩn chống nước **IP67**; **2 điện cực inox 316 (A4)** ở đáy chống ăn mòn.
- **Nguồn & kết nối**: Pin cúc áo **CR2477** (tuổi thọ dự kiến **≥ 2 năm**), kết nối không dây tầm **10–15 m** xuyên qua 1–2 lớp tường.

### 3.4. Ứng dụng & Web quản lý DORIS
- Theo dõi mức cảnh báo hiện tại, dự báo ngập 6 giờ, lượng mưa & mực triều cường, tình trạng pin đèn pin và cảm biến.
- Điều chỉnh đèn, âm lượng, tắt còi khi đã thức dậy xử lý; xem checklist việc cần làm ngay.
- Đồng bộ thông báo qua **Telegram / Web App**; tích hợp thanh trượt giả lập *"Lượng mưa – Triều cường"* phục vụ kiểm thử và trình diễn.

---

## 4. Hệ thống 4 mức cảnh báo & Nguyên tắc an toàn

### 4.1. Bảng 4 mức cảnh báo

| Mức | Trạng thái | Điều kiện kích hoạt | Tín hiệu ánh sáng | Âm thanh & Hành động |
|---|---|---|---|---|
| **0** | **Bình thường** | Không có nước | Vàng ấm (`2700–3000K`) làm đèn ngủ / trang trí | Im lặng; đèn pin sạc trên trạm |
| **1** | **Chuẩn bị** | Dự báo mưa + triều cao (trước **~6 giờ**, nhắc lại **1–2 giờ**) | Xanh dương gợn sóng nhẹ | Phát giọng nói 1 lần: *"Tối nay có nguy cơ ngập, hãy kê đồ lên cao."* |
| **2** | **Nước vào nhà** | Cảm biến ướt liên tục **≥ 30 giây** | Cam, cột sáng dâng | Bíp ngắt quãng + *"Nước đang vào nhà."* *(có thể bấm tắt âm)* |
| **3** | **Nước dâng** | Cảm biến ướt **≥ 10 phút** và mưa/triều vẫn lên | Đỏ nháy + đèn trắng rọi sàn | Còi báo động + *"Nước đang dâng. Đừng chạm vào ổ cắm."* + đèn pin tự sáng mạnh |

### 4.2. Trạng thái đặc biệt & Nguyên tắc cốt lõi
- **Khi mất điện lưới**: Mạch tự chuyển sang pin dự phòng (`AO3401 + SS34`), giữ nguyên màu đèn theo mức cảnh báo hiện tại, đèn pin tự bật sáng mạnh và loa đọc checklist lưu sẵn: *(1) Ngắt cầu dao · (2) Kê đồ lên cao · (3) Dắt xe lên cao*. **Mất điện không đồng nghĩa với báo ngập** — trạm chỉ báo ngập khi có tín hiệu từ DORIS Sensor.
- **Khi lỗi cảm biến**: Đèn trắng nháy chậm và phát giọng nói *"Cảm biến bị lỗi."* — tuyệt đối không hiển thị trạng thái "an toàn".
- **Ánh sáng trước, âm thanh khi cần**: Giảm ô nhiễm tiếng ồn; loa chỉ đọc nhắc một lần khi chuyển mức (riêng Mức 3 giữ còi để đảm bảo an toàn).
- **Hoạt động độc lập khi mất mạng**: Dự báo AI chỉ bổ sung Mức 1 và **không bao giờ** chặn cảnh báo từ cảm biến. Khi mất Internet, Mức 2 và Mức 3 vẫn chạy đầy đủ tại chỗ.
- **An toàn điện**: Tuyệt đối không đưa điện lưới 220V vào trong vỏ mạch điều khiển; cấp nguồn qua adapter **5V 2A** hợp quy và cầu chì tự phục hồi **PTC 1A**.

---

## 5. Bộ não AI 2 tầng & 7 Biện pháp chống báo giả

### 5.1. Kiến trúc AI 2 tầng
1. **Tầng 1 — Dự báo theo khu vực**: Kết hợp dữ liệu mưa theo giờ từ **Open-Meteo API** (theo tọa độ nhà) và bảng thủy triều trạm **Phú An** (nạp sẵn CSV; mốc báo động I: `1,50 m`, II: `1,60 m`, III: `1,70 m`).
2. **Tầng 2 — Cá nhân hóa theo từng ngôi nhà**: Ghi nhận nhật ký các lần cảm biến ướt kèm lượng mưa và mực triều thực tế để tự hiệu chỉnh ngưỡng cảnh báo riêng sau **2–3 trận ngập**.
3. **Lộ trình triển khai**:
   - **V1**: Chấm điểm nguy cơ theo luật, chạy trực tiếp trên ESP32.
   - **V2**: Mô hình máy học (Decision Tree / Logistic Regression) khi tích lũy đủ dữ liệu thực tế.

### 5.2. 7 Biện pháp chống báo giả
1. **Hai mốc thời gian**: Nước lau nhà chỉ ướt thoáng qua (tối đa mức Cam); chỉ khi nước đọng lâu kèm mưa/triều mới lên mức Đỏ.
2. **Xác nhận theo thời gian**: Đạt **3/5 lần đọc** trong 3 giây và ướt liên tục **≥ 30 giây** mới kích hoạt Mức 2.
3. **Đối chiếu dữ liệu**: Nếu cảm biến ướt nhưng trời khô và triều thấp → hỏi xác nhận người dùng trước khi báo Đỏ.
4. **Cấp xung đảo cực khi đọc**: Ngăn điện phân đầu dò, tránh trôi giá trị điện cực.
5. **Nút `"Lau nhà"`**: Tạm tắt cảnh báo Mức 2 trong **15 phút** (Mức 3 vẫn luôn hoạt động).
6. **Nút `"Báo nhầm"`**: Ghi nhận sự cố báo sai để tinh chỉnh ngưỡng và làm dữ liệu huấn luyện.
7. **Tín hiệu heartbeat định kỳ**: Cảm biến gửi tín hiệu "còn sống"; mất kết nối hoặc pin yếu sẽ báo lỗi ngay.

---

## 6. Vật liệu & Thiết kế bền vững (Eco-Design)

- **Vật liệu chế tạo**:
  - *Mẫu thử*: In 3D **PETG** kết hợp tán đồng cấy nóng.
  - *Sản xuất hàng loạt*: Ép phun **PC-ABS** (thân trạm và vỏ đèn), **PC** khuếch tán sáng, **ABS + gioăng silicone** (vỏ cảm biến), **inox 316** (điện cực và vít).
- **Thiết kế module hóa**: Hạn chế keo dán, ưu tiên liên kết bằng vít để dễ tháo lắp, sửa chữa và thay thế riêng từng cụm (Station / Lamp / Sensor / pin). Bao bì giấy vừa kích thước, chèn vật liệu tái chế và có định hướng thu hồi pin/bo mạch khi hết vòng đời.

---

## 7. Dự trù kinh tế & Chính sách tiếp cận

### 7.1. Chi phí & Giá bán dự kiến *(DORIS Standard)*
- **Tổng chi phí sản xuất**: **1.180.000đ / bộ** (gồm linh kiện điện tử 650k, vỏ/lắp ráp/bao bì 280k, khấu hao đầu tư 120k, marketing 70k, vận hành & dự phòng 60k).
- **Giá bán lẻ đề xuất**:
  - **DORIS Standard**: **1.690.000đ** *(thân trạm, cảm biến, chiếu sáng dự phòng — biên lợi nhuận gộp ~30,2%)*.
  - **DORIS Plus**: **2.390.000đ** *(bổ sung đèn pin tháo rời và cảm biến thứ hai)*.

### 7.2. Chính sách hỗ trợ tiếp cận
- **Mua theo nhóm** (qua tổ dân phố / khu trọ): giảm **5–10%**.
- **Trả góp 12 tháng**: khoảng **141.000đ/tháng**.
- **Thuê theo mùa mưa** (tháng 6–11): **250.000 – 350.000đ/mùa**.
- **Hỗ trợ cộng đồng & CSR**: Cứ 10 bộ bán ra dành 1 bộ hỗ trợ hộ khó khăn (`10%` sản lượng), kết hợp tài trợ từ doanh nghiệp/ngân hàng.

---

## 8. Hướng phát triển & Kiểm nghiệm tiếp theo

- Chế tạo mẫu thử hoàn chỉnh và kiểm nghiệm thực tế trong điều kiện nước bẩn, bùn đất và độ ẩm cao.
- Đo kiểm lực cắm/rút cổng USB-C (`≤ 20 N`), lực giữ nam châm, độ kín nước **IP67** của cảm biến, thời lượng pin thực tế và độ ổn định khi mất điện/mất mạng.
- Tiếp tục tối ưu chi phí sản xuất hàng loạt và hoàn thiện trải nghiệm ứng dụng di động/web.
