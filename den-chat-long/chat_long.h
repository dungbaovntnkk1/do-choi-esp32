// Mô phỏng chất lỏng trên lưới 16x16. Không phụ thuộc Arduino nên chạy thử được trên máy tính.
// Mỗi hạt chiếm đúng một ô, vì vậy "nước" không bao giờ mất đi hay chồng lên nhau.
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>

constexpr int RONG = 16;
constexpr int CAO = 16;
constexpr int SO_HAT = 96;  // 96/256 ô, tức khoảng 1/3 màn hình

enum CheDo : uint8_t { NUOC, DUNG_NHAM, CAT, CAU_VONG, SO_CHE_DO };

struct Mau { uint8_t r, g, b; };

class ChatLong {
 public:
  void batDau(uint32_t hatGiong = 1) {
    rng_ = hatGiong ? hatGiong : 1;
    memset(o_, 0, sizeof(o_));
    memset(sang_, 0, sizeof(sang_));
    for (int i = 0; i < SO_HAT; i++) {
      Hat &h = hat_[i];
      const int cx = i % RONG, cy = i / RONG;
      h = {cx + 0.5f, cy + 0.5f, 0, 0, uint8_t(i & 1)};
      o_[cy][cx] = i + 1;
      thuTu_[i] = i;
    }
  }

  // gx, gy: trọng lực trong mặt phẳng LED, đơn vị g (x sang phải, y xuống dưới).
  void buoc(float gx, float gy, CheDo cheDo) {
    gx_ = gx;
    gy_ = gy;
    sapXep();
    const float doLon = sqrtf(gx * gx + gy * gy);
    const float goc = atan2f(gy, gx);
    for (int i = 0; i < SO_HAT; i++) capNhat(hat_[thuTu_[i]], thuTu_[i] + 1, doLon, goc, cheDo);
  }

  void ve(Mau anh[CAO][RONG], CheDo cheDo) {
    const float doLon = sqrtf(gx_ * gx_ + gy_ * gy_);
    const float ux = doLon > 0.05f ? gx_ / doLon : 0, uy = doLon > 0.05f ? gy_ / doLon : 0;
    for (int y = 0; y < CAO; y++) {
      for (int x = 0; x < RONG; x++) {
        const int id = o_[y][x];
        float r = 0, g = 0, b = 0;
        if (id) {
          const Hat &h = hat_[id - 1];
          const float sau = kep(0.5f + ((x - 7.5f) * ux + (y - 7.5f) * uy) / 15.0f, 0, 1);
          const float nhanh = kep(sqrtf(h.vx * h.vx + h.vy * h.vy) * 1.6f, 0, 1);
          mauHat(cheDo, id - 1, sau, nhanh, r, g, b);
        }
        float *s = sang_[y][x];
        const float k = id ? 0.45f : 0.22f;  // sáng lên nhanh, tắt chậm để có vệt mềm
        s[0] += (r - s[0]) * k;
        s[1] += (g - s[1]) * k;
        s[2] += (b - s[2]) * k;
        anh[y][x] = {uint8_t(s[0]), uint8_t(s[1]), uint8_t(s[2])};
      }
    }
  }

  bool coHat(int x, int y) const { return o_[y][x] != 0; }

  // Dùng khi kiểm thử: mỗi hạt nằm đúng ô đã ghi, không ô nào thừa.
  bool hopLe() const {
    int dem = 0;
    for (int y = 0; y < CAO; y++)
      for (int x = 0; x < RONG; x++) dem += o_[y][x] != 0;
    if (dem != SO_HAT) return false;
    for (int i = 0; i < SO_HAT; i++) {
      const Hat &h = hat_[i];
      if (!(h.x >= 0 && h.x < RONG && h.y >= 0 && h.y < CAO)) return false;
      if (o_[int(h.y)][int(h.x)] != i + 1) return false;
    }
    return true;
  }

 private:
  struct Hat { float x, y, vx, vy; uint8_t ben; };

  static constexpr float GIA_TOC = 0.05f;    // ô/bước² ứng với 1 g
  static constexpr float TOC_DO_MAX = 0.9f;  // dưới 1 ô/bước để hạt không nhảy xuyên nhau
  static constexpr float NAY = -0.35f;
  static constexpr int CHAY_NGANG = 3;       // số ô tối đa chảy ngang mỗi bước

  static float kep(float v, float a, float b) { return v < a ? a : v > b ? b : v; }

  float ngauNhien() {  // xorshift32, trả về [0, 1)
    rng_ ^= rng_ << 13;
    rng_ ^= rng_ >> 17;
    rng_ ^= rng_ << 5;
    return (rng_ >> 8) / 16777216.0f;
  }

  // Hạt ở phía thấp đi trước để nhường chỗ cho hạt phía trên.
  void sapXep() {
    float khoa[SO_HAT];
    for (int i = 0; i < SO_HAT; i++) khoa[i] = hat_[i].x * gx_ + hat_[i].y * gy_;
    for (int i = 1; i < SO_HAT; i++) {
      const uint8_t t = thuTu_[i];
      int j = i - 1;
      while (j >= 0 && khoa[thuTu_[j]] < khoa[t]) {
        thuTu_[j + 1] = thuTu_[j];
        j--;
      }
      thuTu_[j + 1] = t;
    }
  }

  bool trong(int x, int y) const {
    return x >= 0 && x < RONG && y >= 0 && y < CAO && !o_[y][x];
  }

  void chuyen(Hat &h, int id, float x, float y) {
    o_[int(h.y)][int(h.x)] = 0;
    h.x = x;
    h.y = y;
    o_[int(y)][int(x)] = id;
  }

  void capNhat(Hat &h, int id, float doLon, float goc, CheDo cheDo) {
    h.vx += gx_ * GIA_TOC;
    h.vy += gy_ * GIA_TOC;
    const float v = sqrtf(h.vx * h.vx + h.vy * h.vy);
    if (v > TOC_DO_MAX) {
      h.vx *= TOC_DO_MAX / v;
      h.vy *= TOC_DO_MAX / v;
    }

    float nx = h.x + h.vx, ny = h.y + h.vy;
    if (nx < 0 || nx >= RONG) { nx = h.x; h.vx *= NAY; }
    if (ny < 0 || ny >= CAO) { ny = h.y; h.vy *= NAY; }

    const int cx = int(h.x), cy = int(h.y), mx = int(nx), my = int(ny);
    if ((mx == cx && my == cy) || trong(mx, my)) {
      chuyen(h, id, nx, ny);
      if (mx != cx || my != cy) return;
    } else if (mx != cx && trong(mx, cy)) {
      chuyen(h, id, nx, h.y);
      h.vy *= NAY;
      return;
    } else if (my != cy && trong(cx, my)) {
      chuyen(h, id, h.x, ny);
      h.vx *= NAY;
      return;
    } else {
      h.vx *= NAY;
      h.vy *= NAY;
    }
    truot(h, id, doLon, goc, cheDo);
  }

  // Hạt bị chặn bên dưới thì trượt chéo xuống; chất lỏng còn chảy ngang để mặt nước phẳng.
  void truot(Hat &h, int id, float doLon, float goc, CheDo cheDo) {
    if (doLon < 0.12f) return;  // đặt nằm ngang: để yên
    static const int8_t DX[8] = {1, 1, 0, -1, -1, -1, 0, 1};
    static const int8_t DY[8] = {0, 1, 1, 1, 0, -1, -1, -1};
    // Thêm nhiễu trước khi làm tròn về 8 hướng, để góc nghiêng lẻ vẫn ra mặt nước đúng độ dốc.
    const int k = int(floorf(goc / 0.7853982f + ngauNhien())) & 7;
    const int cx = int(h.x), cy = int(h.y);
    if (trong(cx + DX[k], cy + DY[k])) return;  // còn rơi thẳng được

    const int ben = h.ben ? 1 : 7;
    for (int lan = 0; lan < 2; lan++) {
      const int d = (k + (lan ? 8 - ben : ben)) & 7;
      if (trong(cx + DX[d], cy + DY[d])) {
        chuyen(h, id, cx + DX[d] + 0.5f, cy + DY[d] + 0.5f);
        return;
      }
    }
    if (cheDo == CAT) return;

    // Chảy ngang nhanh về phía có chỗ trũng; nếu không có thì đứng yên để mặt nước không nhấp nháy.
    for (int lan = 0; lan < 2; lan++) {
      const int d = (k + (h.ben ? 2 : 6)) & 7;
      for (int n = 1; n < RONG && trong(cx + n * DX[d], cy + n * DY[d]); n++) {
        if (!trong(cx + n * DX[d] + DX[k], cy + n * DY[d] + DY[k])) continue;
        const int di = n < CHAY_NGANG ? n : CHAY_NGANG;
        chuyen(h, id, cx + di * DX[d] + 0.5f, cy + di * DY[d] + 0.5f);
        return;
      }
      h.ben ^= 1;
    }
  }

  // sau: 0 ở phía trên, 1 ở đáy. nhanh: 0 đứng yên, 1 nhanh nhất.
  static void mauHat(CheDo cheDo, int i, float sau, float nhanh, float &r, float &g, float &b) {
    switch (cheDo) {
      case DUNG_NHAM:
        r = 255; g = 110 * (1 - sau) + 90 * nhanh; b = 25 * nhanh;
        break;
      case CAT:
        r = 235; g = 135 + (i % 5) * 9; b = 25 + (i % 3) * 10;
        break;
      case CAU_VONG: {
        const float t = 6.2831853f * i / SO_HAT;
        r = 128 + 127 * cosf(t); g = 128 + 127 * cosf(t - 2.0943951f); b = 128 + 127 * cosf(t + 2.0943951f);
        break;
      }
      default:  // NUOC: đáy xanh đậm, mặt xanh ngọc, bắn tung thì trắng
        r = 150 * nhanh * nhanh; g = 170 * (1 - sau) + 20 + 65 * nhanh; b = 255;
    }
  }

  Hat hat_[SO_HAT];
  uint8_t thuTu_[SO_HAT];
  uint8_t o_[CAO][RONG];
  float sang_[CAO][RONG][3];
  float gx_ = 0, gy_ = 1;
  uint32_t rng_ = 1;
};
