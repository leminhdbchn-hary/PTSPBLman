# Mèo Chuột

Ứng dụng nhỏ cho Windows 10/11 (64-bit): con trỏ chuột thành một quả bóng, kèm bé rồng 3D hoặc chú mèo đuổi theo trên toàn màn hình.

| Bạn làm | Bé làm |
| --- | --- |
| Di chuột | Đuổi theo bóng. Rồng xoay người theo hướng chuột: chậm thì đi, nhanh thì xoè cánh bay |
| Bấm chuột | Giơ chân đập bóng, bóng bẹp rồi nảy lên |
| Giữ và kéo | Chạy theo quả bóng đang lăn |
| Cuộn | Mèo lăn tròn. Rồng bay lên xoay tít |
| Xoay chuột vòng vòng | Rồng chóng mặt: bung bão lá, loạng choạng rồi ngất vài giây |
| Để yên | Ngồi, sau 6 giây thì ngủ |
| Nháy chuột phải 3 lần | Biến mất, chỉ còn quả bóng. Nháy 3 lần nữa thì hiện lại |

- Chấm nhỏ giữa quả bóng là đúng điểm bấm. Chấm vàng nghĩa là đang ở trên liên kết.
- Bấm chuột phải vào biểu tượng mèo ở khay hệ thống để đổi bé (rồng Lá Non, 7 kiểu mèo), kích cỡ, giữ mũi tên gốc, tự chạy khi mở máy hoặc thoát.
- **Ctrl+Alt+Q**: tắt hẳn. Mở bản mới khi bản cũ còn chạy thì bản cũ tự tắt.
- **Ctrl+Alt+M**: tạm nghỉ / chạy lại.
- Không dùng mạng. Cài đặt lưu ở `HKEY_CURRENT_USER\Software\MeoChuot`.

## Biên dịch
Trên Linux: cài `g++-mingw-w64-x86-64` rồi chạy `./build.sh`, được file `MeoChuot.exe`.

`draw.h` vẽ mèo và bóng, `main.cpp` xử lý chuột, chuyển động và khay hệ thống, `sheet.cpp` vẽ mọi tư thế ra PNG để xem khi sửa hình.

`rong.h` phát các khung hình rồng đã quay sẵn trong `rong/`. Mô hình 3D gốc không nằm trong kho này; `quay/het.sh` là công cụ quay lại hoặc quay thêm bé khác từ mô hình đó.
