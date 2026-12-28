// Đèn chất lỏng: nghiêng hộp thì "nước" LED chảy theo.
// Thư viện cần cài: FastLED. Bo mạch: "ESP32 Dev Module".
#include <FastLED.h>
#include <Wire.h>
#include "chat_long.h"

// ---- Chân nối dây ----
constexpr int CHAN_LED = 13;
constexpr int CHAN_SDA = 21;
constexpr int CHAN_SCL = 22;
constexpr int CHAN_NUT = 27;  // nút nối giữa chân này và GND

// ---- Chỉnh ở đây nếu hình hoặc hướng chảy bị sai ----
constexpr bool ZICZAC = true;       // tấm LED đi dây ziczac (loại phổ biến)
constexpr bool LED_LAT_X = false;   // hình bị lật trái phải
constexpr bool LED_LAT_Y = false;   // hình bị lật trên dưới
constexpr bool DOI_TRUC = false;    // nghiêng trái phải mà nước chạy lên xuống
constexpr bool DAO_X = false;       // nước chảy ngược theo chiều ngang
constexpr bool DAO_Y = false;       // nước chảy ngược theo chiều dọc

// Giới hạn dòng của LED. Tấm 256 LED có thể đòi khoảng 15 A nếu sáng trắng hết cỡ, đừng bỏ dòng này.
constexpr int DONG_TOI_DA_MA = 1500;

constexpr uint8_t DO_SANG[] = {25, 60, 120};
constexpr uint32_t MOI_KHUNG_MS = 16;

CRGB leds[RONG * CAO];
Mau anh[CAO][RONG];
ChatLong chatLong;
uint8_t cheDo = NUOC;
uint8_t mucSang = 1;
uint8_t diaChiMpu = 0;  // 0 = không thấy cảm biến
float gx = 0, gy = 1;

void ghiMpu(uint8_t thanhGhi, uint8_t giaTri) {
  Wire.beginTransmission(diaChiMpu);
  Wire.write(thanhGhi);
  Wire.write(giaTri);
  Wire.endTransmission();
}

void timMpu() {
  for (uint8_t dc = 0x68; dc <= 0x69; dc++) {
    Wire.beginTransmission(dc);
    if (Wire.endTransmission() == 0) {
      diaChiMpu = dc;
      ghiMpu(0x6B, 0x00);  // đánh thức cảm biến
      ghiMpu(0x1A, 0x03);  // lọc nhiễu, khoảng 44 Hz
      ghiMpu(0x1C, 0x08);  // thang đo ±4 g
      Serial.printf("Thay MPU6050 o dia chi 0x%02X\n", dc);
      return;
    }
  }
  Serial.println("KHONG thay MPU6050, chay che do tu xoay. Kiem tra day SDA, SCL, 3V3, GND.");
}

bool docMpu(float &ax, float &ay) {
  Wire.beginTransmission(diaChiMpu);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(diaChiMpu, uint8_t(4)) != 4) return false;
  const uint8_t b0 = Wire.read(), b1 = Wire.read(), b2 = Wire.read(), b3 = Wire.read();
  ax = int16_t(b0 << 8 | b1) / 8192.0f;
  ay = int16_t(b2 << 8 | b3) / 8192.0f;
  return true;
}

void capNhatTrongLuc() {
  if (!diaChiMpu) {
    const float t = millis() / 2500.0f;
    gx = sinf(t);
    gy = cosf(t);
    return;
  }
  float ax, ay;
  if (!docMpu(ax, ay)) return;  // lỗi thoáng qua: giữ giá trị cũ
  if (DOI_TRUC) { const float t = ax; ax = ay; ay = t; }
  gx = DAO_X ? -ax : ax;
  gy = DAO_Y ? -ay : ay;
}

// Bấm ngắn: đổi kiểu. Giữ trên 0,6 giây: đổi độ sáng.
void xuLyNut() {
  static bool dangNhan = false, daGiu = false;
  static uint32_t tuLuc = 0;
  const bool nhan = digitalRead(CHAN_NUT) == LOW;
  const uint32_t luc = millis();
  if (nhan && !dangNhan) {
    dangNhan = true;
    daGiu = false;
    tuLuc = luc;
  } else if (nhan && !daGiu && luc - tuLuc > 600) {
    daGiu = true;
    mucSang = (mucSang + 1) % (sizeof(DO_SANG) / sizeof(DO_SANG[0]));
    FastLED.setBrightness(DO_SANG[mucSang]);
  } else if (!nhan && dangNhan) {
    dangNhan = false;
    if (!daGiu && luc - tuLuc > 30) cheDo = (cheDo + 1) % SO_CHE_DO;
  }
}

int viTriLed(int x, int y) {
  if (LED_LAT_X) x = RONG - 1 - x;
  if (LED_LAT_Y) y = CAO - 1 - y;
  return y * RONG + ((ZICZAC && (y & 1)) ? RONG - 1 - x : x);
}

void setup() {
  Serial.begin(115200);
  pinMode(CHAN_NUT, INPUT_PULLUP);
  FastLED.addLeds<WS2812B, CHAN_LED, GRB>(leds, RONG * CAO);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, DONG_TOI_DA_MA);
  FastLED.setBrightness(DO_SANG[mucSang]);
  FastLED.clear(true);
  Wire.begin(CHAN_SDA, CHAN_SCL);
  Wire.setClock(400000);
  delay(100);
  timMpu();
  chatLong.batDau(esp_random());
}

void loop() {
  static uint32_t truoc = 0;
  xuLyNut();
  if (millis() - truoc < MOI_KHUNG_MS) return;
  truoc = millis();

  capNhatTrongLuc();
  chatLong.buoc(gx, gy, CheDo(cheDo));
  chatLong.ve(anh, CheDo(cheDo));
  for (int y = 0; y < CAO; y++)
    for (int x = 0; x < RONG; x++)
      leds[viTriLed(x, y)] = CRGB(anh[y][x].r, anh[y][x].g, anh[y][x].b);
  FastLED.show();
}
