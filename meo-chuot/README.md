# Mèo Chuột

Ứng dụng nhỏ cho Windows 10/11 (64-bit) và macOS 11 trở lên (chip Apple và Intel): con trỏ chuột thành một quả bóng, kèm một bé 3D đuổi theo (rồng Lá Non, rồng trắng Tuyết, mèo đen) trên toàn màn hình.

| Bạn làm | Bé làm |
| --- | --- |
| Di chuột | Đuổi theo bóng. Bé xoay người theo hướng chuột: chậm thì đi, nhanh thì rồng bay, mèo phi |
| Bấm chuột | Giơ chân đập bóng, bóng bẹp rồi nảy lên |
| Giữ và kéo | Chạy theo quả bóng đang lăn |
| Cuộn | Mèo cuộn thành quả cầu rồi lăn. Rồng bay lên xoay tít |
| Xoay chuột vòng vòng | Bé chóng mặt: bung bão lá, bão tuyết hoặc sao, loạng choạng rồi ngất vài giây |
| Để yên | Ngồi, sau 6 giây thì ngủ |
| Nháy chuột phải 3 lần | Biến mất, chỉ còn quả bóng. Nháy 3 lần nữa thì hiện lại |

- Chấm nhỏ giữa quả bóng là đúng điểm bấm. Chấm vàng nghĩa là đang ở trên liên kết.
- Bấm chuột phải vào biểu tượng mèo ở khay hệ thống để đổi bé, kích cỡ, giữ mũi tên gốc, tự chạy khi mở máy hoặc thoát.
- **Ctrl+Alt+Q**: tắt hẳn. Mở bản mới khi bản cũ còn chạy thì bản cũ tự tắt.
- **Ctrl+Alt+M**: tạm nghỉ / chạy lại.
- Không dùng mạng. Cài đặt lưu ở `HKEY_CURRENT_USER\Software\MeoChuot`.

## Trên macOS
- Kéo `MeoChuot.app` vào thư mục Ứng dụng rồi mở. App chưa có chữ ký của Apple nên lần đầu bị chặn: vào **Cài đặt hệ thống > Quyền riêng tư & Bảo mật**, kéo xuống, bấm **Vẫn mở** (Open Anyway).
- Đổi bé, đổi cỡ, tự chạy (macOS 13 trở lên): bấm biểu tượng mèo trên thanh menu.
- **Control+Option+Q**: tắt hẳn. **Control+Option+M**: tạm nghỉ / chạy lại.
- Mũi tên chuột gốc vẫn hiện, vì macOS không cho app thay con trỏ của cả hệ thống.
- App không xin quyền nào, không đọc bàn phím, không dùng mạng.

## Biên dịch
Trên Linux: cài `g++-mingw-w64-x86-64` rồi chạy `./build.sh`, được file `MeoChuot.exe`. Bản chỉ có mèo đen: `./build.sh MeoDen.exe meo`.

Trên máy Mac: `mac/build.sh <thư mục ra>` (thêm `meo` để được bản chỉ có mèo, `MeoDen.app`); `mac/thu.sh` chạy thử và chụp màn hình. GitHub Actions tự làm cả hai mỗi khi mã trên nhánh thay đổi.

`dong.h` là chuyển động dùng chung; `main.cpp` là phần Windows (chuột, con trỏ, khay hệ thống); `mac/app.mm` và `mac/loi.cpp` là phần macOS, `mac/nen/` vẽ lại các hàm GDI+ bằng CoreGraphics; `rong.h` nạp và phát khung hình, vẽ các chiêu; `draw.h` vẽ quả bóng.

`meo.h` là mèo đen: bộ xương 3D được tính và vẽ trực tiếp từng khung hình.

`khung/` là các khung hình rồng đã quay sẵn; mô hình 3D của rồng không nằm trong kho này. `quay/het.sh` là công cụ quay lại hoặc quay thêm bé.

`webp/` là phần giải nén của thư viện libwebp (giấy phép BSD, xem `webp/COPYING`).
