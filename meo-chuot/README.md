# Mèo Chuột

Ứng dụng nhỏ cho Windows 10/11 (64-bit): con trỏ chuột thành một quả bóng, kèm một bé 3D đuổi theo (rồng Lá Non, rồng trắng Tuyết, mèo đen) trên toàn màn hình.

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

## Biên dịch
Trên Linux: cài `g++-mingw-w64-x86-64` rồi chạy `./build.sh`, được file `MeoChuot.exe`. Bản chỉ có mèo đen: `./build.sh MeoDen.exe meo`.

`main.cpp` xử lý chuột, chuyển động và khay hệ thống; `rong.h` nạp và phát khung hình, vẽ các chiêu; `draw.h` vẽ quả bóng.

`meo.h` là mèo đen: bộ xương 3D được tính và vẽ trực tiếp từng khung hình.

`khung/` là các khung hình rồng đã quay sẵn; mô hình 3D của rồng không nằm trong kho này. `quay/het.sh` là công cụ quay lại hoặc quay thêm bé.

`webp/` là phần giải nén của thư viện libwebp (giấy phép BSD, xem `webp/COPYING`).
