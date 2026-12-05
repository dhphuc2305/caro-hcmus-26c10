# Hệ Thống Chủ Đề (Themes)

Trò chơi tích hợp sẵn **13 chủ đề** mặc định (`00_doraemon`, `01_tet` đến `12_retro`) và hỗ trợ mở rộng thêm các chủ đề mới (tối đa **32 chủ đề**).

## 1. Danh sách 13 thư mục chủ đề tích hợp sẵn
- `00_doraemon` — Doraemon (Demo sẵn bộ `background.png` + 5 nhân vật `char1.png`..`char5.png`)
- `01_tet` — Tết Cổ Truyền
- `02_knight` — Hiệp Sĩ Hoàng Gia
- `03_cyber` — Vũ Trụ Neon
- `04_ocean` — Đại Dương Sâu
- `05_forest` — Rừng Nguyên Sinh
- `06_ninja` — Nhẫn Giả
- `07_school` — Tuổi Học Trò
- `08_candy` — Vương Quốc Kẹo
- `09_ice` — Băng Giá Bắc Cực
- `10_lava` — Hỏa Ngục Dung Nham
- `11_egypt` — Ai Cập Cổ Đại
- `12_retro` — Điện Tử 4 Nút

## 2. Tuỳ biến hình ảnh riêng cho từng chủ đề
Trong mỗi thư mục `themes/<ten_chu_de>/`, bạn có thể đặt các file ảnh `.png` hoặc `.jpg` (nếu không có ảnh, game tự vẽ đồ hoạ vector theo chủ đề đó):
- **Background:** `bg.png` (dùng chung) hoặc tách riêng `bg_menu.png` và `bg_game.png`
- **Quân X và O:** `x.png`, `o.png`
- **6 Nhân vật riêng:** `char1.png`, `char2.png`, `char3.png`, `char4.png`, `char5.png`, `char6.png`

## 3. Thêm chủ đề mới (Chủ đề thứ 13, 14, ...)
Tạo thêm thư mục con bất kỳ trong `themes/` (ví dụ: `themes/13_mua_he/`), đặt các file ảnh như mục 2 và (tuỳ chọn) tạo file `theme.txt`:
```text
Mùa Hè Rực Rỡ
Sunny Summer
```
(Dòng 1: Tên Tiếng Việt, Dòng 2: Tên Tiếng Anh). Game sẽ tự động quét và thêm vào mục **Cài Đặt -> Chủ đề**.
