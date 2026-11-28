# PlantGame – Thiết kế (đã chốt, ngày 2)

## 1. Tổng quan
Game nuôi cây 2D (C++ / Qt). Người chơi đăng ký, chọn hạt khởi đầu (hoa hoặc cây), chăm sóc cây trong tối đa 5 slot, thu hoạch để kiếm coins, mua đồ ở Shop, lên level đến 100.

## 2. Luật chơi
| Cơ chế | Luật |
|---|---|
| Khởi đầu | Chọn 1 trong 2 hạt: cây thu hoạch 1 lần (củ cải) hoặc cây hái trái (cà chua). 100 coins, 1 slot |
| Water | −1%/phút. Tưới +20% |
| Nutrient | 12 giờ sau lần bón gần nhất: −1%/giờ. Sau 12 giờ: −1% mỗi 10 phút |
| Bón phân | +25% Nutrient, rút ngắn 5 phút thời gian lớn. Bón lần thứ 4 trong 10 phút thì cây chết (có hộp thoại cảnh báo trước) |
| Health | Hồi phục khi Water ≥ 40% và Nutrient ≥ 20%; giảm khi Water < 15% hoặc Nutrient < 20%; về 0 thì cây héo |
| Sâu | Thoát ≥ 15 phút rồi vào lại: mỗi cây 40% bị sâu, số sâu = 1 + (giờ vắng ÷ 2), tối đa 5. Mỗi con: Health −5% ngay, rồi −1%/phút. Bấm vào sâu để gỡ (+2 XP). Bỏ mặc thì 10 phút thêm 1 con |
| Offline | Cây vẫn phát triển nhưng chậm 50%, tối đa 8 giờ; Water không xuống dưới 10%, Nutrient không xuống dưới 20% |
| Thu hoạch | Giá = giá gốc × (Health / 100) |
| Slot | Mở thêm bằng coins: 200 → 400 → 800 → 1600 (tối đa 5) |
| Level | XP lên level kế = 30 + 5×level; thưởng 10×level coins; mỗi 5 level tặng 1 vật phẩm; tối đa level 100 |

## 3. Các loại cây
| Lớp | Hành vi khi chín | Sau đó |
|---|---|---|
| Crop | Thu hoạch 1 lần lấy coins | Slot tự trống |
| FruitTree | Hái trái, trái mọc lại sau một khoảng thời gian | Cây ở lại |
| OrnamentalPlant | Không có sản phẩm, tích XP thụ động mỗi giờ (chưa có asset, làm sau) | Để lại hoặc xúc cây |

| Loài | Lớp | Giá hạt | Giá bán | Thời gian lớn | Số khung hình |
|---|---|---|---|---|---|
| radish (củ cải) | Crop | 10 | 25 | 15 phút | 8 |
| carrot (cà rốt) | Crop | 20 | 50 | 30 phút | 16 |
| cabbage (bắp cải) | Crop | 35 | 90 | 45 phút | 20 |
| pumpkin (bí ngô) | Crop | 100 | 260 | 90 phút | 20 |
| tomato (cà chua) | FruitTree | 60 | 40/lần hái | 60 phút (trái mọc lại 30 phút) | 20 |
| pepper (ớt) | FruitTree | 50 | 35/lần hái | 50 phút (25 phút) | 12 |
| eggplant (cà tím) | FruitTree | 55 | 38/lần hái | 50 phút (25 phút) | 9 |
| cucumber (dưa leo) | FruitTree | 60 | 40/lần hái | 60 phút (30 phút) | 20 |

Hình ảnh: mỗi loài có chuỗi khung hình 32×32; khung hiển thị chọn theo tiến độ lớn `frame = progress / growMinutes × (số khung − 1)`. Cây héo được tạo bằng code (đổi sang tông xám/nâu), không cần asset riêng.

## 4. Nguyên tắc kiến trúc
- `core/` không dùng Qt. `ui/` chỉ hiển thị và gọi `core/`.
- Thời gian tính theo mốc, không trừ theo timer: `advance(minutes, rate, offline)` dùng chung cho online và offline.
- `Clock::timeScale` cho phép tua nhanh (x1/x10/x60) để demo.
- Loài cây là dữ liệu (`SpeciesInfo`); lớp con theo hành vi (`Crop`, `FruitTree`, `OrnamentalPlant`).
- Pattern: Factory (`PlantFactory`), Singleton (`GameManager`), Strategy (`PasswordHasher`).
- Lưu dữ liệu: JSON, mỗi tài khoản một file.

## 5. Ưu tiên
- P0: lõi cây, mô hình thời gian, 5 slot, lưu JSON, đăng nhập, thu hoạch/bán.
- P1: Shop, Bag, bón phân và cơ chế chết, sâu, offline.
- P2: skin chậu, đồ trang trí cây, thưởng level, Decorate. (cắt trước nếu trễ)
