# Mèo Chuột

Ứng dụng nhỏ cho Windows 10/11 (64-bit): con trỏ chuột thành một quả bóng, kèm chú mèo đuổi theo trên toàn màn hình. Hình vẽ và mã đều tự làm.

| Bạn làm | Mèo làm |
| --- | --- |
| Di chuột | Chạy đuổi theo bóng |
| Bấm chuột | Giơ chân đập bóng, bóng bẹp rồi nảy lên |
| Giữ và kéo | Chạy theo quả bóng đang lăn |
| Cuộn | Cuộn mình lăn tròn |
| Để yên | Ngồi, sau 6 giây thì ngủ |

- Chấm nhỏ giữa quả bóng là đúng điểm bấm. Chấm vàng nghĩa là đang ở trên liên kết.
- Bấm chuột phải vào biểu tượng mèo ở khay hệ thống để đổi màu lông (7 kiểu), kích cỡ, giữ mũi tên gốc, tự chạy khi mở máy hoặc thoát.
- **Ctrl+Alt+M**: cho mèo nghỉ / gọi mèo ra lại.
- Không dùng mạng. Cài đặt lưu ở `HKEY_CURRENT_USER\Software\MeoChuot`.

## Biên dịch
Trên Linux: cài `g++-mingw-w64-x86-64` rồi chạy `./build.sh`, được file `MeoChuot.exe`.

`draw.h` vẽ mèo và bóng, `main.cpp` xử lý chuột, chuyển động và khay hệ thống, `sheet.cpp` vẽ mọi tư thế ra PNG để xem khi sửa hình.
