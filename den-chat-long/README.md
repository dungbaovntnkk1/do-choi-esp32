# Đèn chất lỏng LED

Một tấm 256 đèn LED đặt trên bàn. Nghiêng hoặc lắc hộp thì "nước" ánh sáng chảy và dồn về phía thấp.

![Mô phỏng trên máy tính](xem-truoc.gif)

*Hình trên là mô phỏng từ đúng đoạn code sẽ chạy trên ESP32, chưa phải ảnh chụp đèn thật.*

Bấm nút để đổi kiểu: nước, dung nham, cát, cầu vồng. Giữ nút để đổi độ sáng (3 mức).

## Linh kiện

| Món | Số lượng | Ghi chú khi mua |
| --- | --- | --- |
| ESP32 DevKit V1 (chip ESP32-WROOM-32) | 1 | Loại 30 hoặc 38 chân đều được |
| Tấm LED WS2812B 16x16, 5V | 1 | Loại dẻo khoảng 16x16 cm |
| Cảm biến MPU6050 (mô-đun GY-521) | 1 | |
| Nguồn 5V 3A | 1 | Kèm jack hoặc cáp để lấy ra 2 dây 5V và GND |
| Nút nhấn | 1 | |
| Điện trở 330 Ω | 1 | 220 đến 470 Ω đều được |
| Tụ hóa 1000 µF, 10V trở lên | 1 | |
| Dây nối, cáp USB có truyền dữ liệu | | Dây nguồn cho tấm LED nên to hơn dây tín hiệu |
| Khung ảnh sâu hoặc hộp, tấm mica trắng sữa | 1 | Đặt mica cách LED khoảng 1 đến 2 cm để ánh sáng mịn |

Chỉ mua thêm IC 74AHCT125 nếu LED chớp loạn: tín hiệu của ESP32 là 3,3V, thấp hơn một chút so với mức chuẩn của LED 5V. Nhiều tấm vẫn chạy tốt khi nối thẳng.

## Nối dây

| Từ | Đến |
| --- | --- |
| Nguồn 5V (+) | 5V của tấm LED, và chân VIN (hoặc 5V) của ESP32 |
| Nguồn GND (−) | GND của tấm LED, và GND của ESP32 |
| ESP32 GPIO 13 | qua điện trở 330 Ω, tới DIN của tấm LED |
| ESP32 3V3 | VCC của MPU6050 |
| ESP32 GND | GND của MPU6050 |
| ESP32 GPIO 21 | SDA của MPU6050 |
| ESP32 GPIO 22 | SCL của MPU6050 |
| ESP32 GPIO 27 | một chân nút nhấn, chân còn lại nối GND |
| Tụ 1000 µF | chân dài (+) vào 5V, chân có vạch (−) vào GND, sát tấm LED |

Gắn MPU6050 vào **mặt sau tấm LED**, mặt có chip quay ra xa người xem, mũi tên Y chỉ lên trên.

### An toàn

- Tắt nguồn khi nối dây. Kiểm tra lại cực + và − trước khi bật, cắm ngược sẽ cháy LED và tụ có thể nổ.
- **Khi cắm USB để nạp code, rút dây 5V khỏi chân VIN của ESP32.** Tấm LED vẫn dùng nguồn 5V riêng, còn GND luôn nối chung. Đừng lấy điện cho tấm LED từ cổng USB máy tính.
- Code giới hạn LED ở 1500 mA. Đừng bỏ giới hạn này: 256 LED sáng trắng hết cỡ có thể đòi khoảng 15 A.

## Nạp code

1. Cài [Arduino IDE](https://www.arduino.cc/en/software).
2. Vào **Boards Manager**, cài **esp32** của Espressif Systems.
3. Vào **Library Manager**, cài **FastLED**.

   Đã biên dịch thành công với esp32 3.3.12 và FastLED 3.10.10. Nếu bản mới hơn báo lỗi, hãy chọn đúng hai bản này.
4. Tải cả thư mục `den-chat-long` về máy rồi mở `den-chat-long.ino`. File `chat_long.h` phải nằm cùng thư mục.
5. Chọn bo **ESP32 Dev Module** và cổng COM, rồi bấm **Upload**. Nếu máy không hiện cổng COM, thử cáp USB khác hoặc cài driver CP210x hay CH340, tùy chip trên bo.
6. Nếu dừng ở `Connecting...`, giữ nút BOOT trên bo cho tới khi bắt đầu nạp.

## Sửa lỗi thường gặp

Các công tắc `true`/`false` nằm ở đầu file `den-chat-long.ino`.

| Hiện tượng | Cách sửa |
| --- | --- |
| Hình vỡ thành sọc, các hàng xen kẽ bị ngược | Đổi `ZICZAC` |
| Nước chảy ngược theo chiều ngang | Đổi `DAO_X` |
| Nước chảy ngược theo chiều dọc | Đổi `DAO_Y` |
| Nghiêng trái phải mà nước chạy lên xuống | Đổi `DOI_TRUC`, rồi chỉnh lại `DAO_X`, `DAO_Y` |
| Nước tự chạy vòng tròn dù không nghiêng | Không thấy MPU6050: kiểm tra 4 dây, xem thông báo ở Serial Monitor 115200 |
| Màu đỏ và xanh lá bị đổi chỗ | Đổi `GRB` thành `RGB` |
| LED chớp loạn | Kiểm tra GND chung, rút ngắn dây GPIO 13, sau đó mới thêm 74AHCT125 |

## Kiểm thử phần mô phỏng

```
g++ -std=c++17 -O2 test/test_chat_long.cpp -o /tmp/t && /tmp/t
```
