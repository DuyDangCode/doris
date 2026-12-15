# Âm Thanh Giọng Nói & Còi Cho DFPlayer Mini

Thẻ nhớ `microSD` cắm vào **DFPlayer Mini** cần được định dạng **`FAT32`** và chứa thư mục **`/mp3/`** với đúng 6 file đặt tên từ `0001.mp3` đến `0006.mp3`:

| Tên file | Ngữ cảnh phát | Nội dung câu thoại |
|---|---|---|
| `0001.mp3` | Mức 1 (AI dự báo ngập) | *"Tối nay có nguy cơ ngập, hãy kê đồ lên cao."* |
| `0002.mp3` | Mức 2 (Nước vào nhà) | *"Nước đang vào nhà."* |
| `0003.mp3` | Mức 3 (Nước dâng khẩn cấp) | *"Nước đang dâng. Đừng chạm vào ổ cắm."* |
| `0004.mp3` | Mất điện lưới | *"Mất điện. Một, ngắt cầu dao. Hai, kê đồ lên cao. Ba, dắt xe lên cao."* |
| `0005.mp3` | Lỗi cảm biến | *"Cảm biến bị lỗi."* |
| `0006.mp3` | Còi hú dự phòng (đã tạo sẵn) | Âm thanh còi hú 2 tần số `1700Hz / 2400Hz` |

## Cách tạo đủ 6 file MP3

1. **Tự động bằng Python (giọng nữ tiếng Việt tự nhiên)**:
   ```bash
   pip install edge-tts
   python3 firmware/audio/generate_voices.py
   ```
2. **Không cần cài Python**: Dùng các trang TTS miễn phí (như `ttsmaker.com`, `micmonster.com`, `vbee.vn`), copy từng câu trong bảng trên, tải về và đổi tên đúng thành `0001.mp3` .. `0005.mp3` đặt cạnh `0006.mp3` trong `firmware/audio/mp3/`, rồi chép toàn bộ thư mục `mp3/` vào gốc thẻ nhớ `microSD`.

> **Mẹo chống rè loa**: Hàn nối tiếp 1 điện trở `1 kΩ` trên dây `ESP32 TX → DFPlayer RX` và cấp nguồn `5V` ổn định cho DFPlayer.
