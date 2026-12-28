// Chạy: g++ -std=c++17 -O2 -Wall -Wextra -fsanitize=address,undefined test_chat_long.cpp -o /tmp/t && /tmp/t
#include <cstdio>
#include <cstdlib>
#include "../chat_long.h"

static int loi = 0;
static void kiemTra(bool dung, const char *ten) {
  printf("%s %s\n", dung ? "OK  " : "LOI ", ten);
  loi += !dung;
}

// Chiều cao trung bình của các hạt dọc theo hướng trọng lực, và mức tốt nhất có thể.
static void doSau(const ChatLong &c, float ux, float uy, float &thuc, float &totNhat) {
  float tat[256];
  int n = 0;
  thuc = 0;
  for (int y = 0; y < CAO; y++)
    for (int x = 0; x < RONG; x++) {
      const float p = x * ux + y * uy;
      tat[n++] = p;
      if (c.coHat(x, y)) thuc += p / SO_HAT;
    }
  qsort(tat, n, sizeof(float), [](const void *a, const void *b) {
    const float d = *(const float *)b - *(const float *)a;
    return d > 0 ? 1 : d < 0 ? -1 : 0;
  });
  totNhat = 0;
  for (int i = 0; i < SO_HAT; i++) totNhat += tat[i] / SO_HAT;
}

int main() {
  ChatLong c;
  Mau anh[CAO][RONG];

  bool dayDu = true, phang = true;
  for (int goc = 0; goc < 360; goc += 15) {
    c.batDau(goc + 1);
    const float ux = cosf(goc * 0.0174533f), uy = sinf(goc * 0.0174533f);
    for (int i = 0; i < 400; i++) {
      c.buoc(ux, uy, NUOC);
      c.ve(anh, NUOC);
      dayDu &= c.hopLe();
    }
    float thuc, tot;
    doSau(c, ux, uy, thuc, tot);
    if (tot - thuc > 0.6f) {
      phang = false;
      printf("  goc %d: lech %.2f o\n", goc, tot - thuc);
    }
  }
  kiemTra(dayDu, "khong mat hat khi nghieng 24 huong");
  kiemTra(phang, "nuoc don ve phia thap va phang mat (lech duoi 0,6 o)");

  // Lắc hộp qua lại 65 độ, chu kỳ 4 giây: nước phải theo kịp chứ không đóng cục.
  c.batDau(5);
  float lech = 0;
  for (int i = 0; i < 960; i++) {
    const float goc = 1.13f * sinf(i / 240.0f * 6.2831853f);
    c.buoc(sinf(goc), cosf(goc), NUOC);
    float thuc, tot;
    doSau(c, sinf(goc), cosf(goc), thuc, tot);
    lech += (tot - thuc) / 960;
  }
  printf("  lech trung binh khi lac: %.2f o\n", lech);
  kiemTra(lech < 1.0f, "nuoc theo kip khi nghieng qua lai");

  bool ben = true;
  srand(7);
  c.batDau(9);
  for (int i = 0; i < 20000; i++) {  // lắc mạnh tới ±4 g ở mọi chế độ
    const CheDo cd = CheDo((i / 500) % SO_CHE_DO);
    c.buoc(rand() % 800 / 100.0f - 4, rand() % 800 / 100.0f - 4, cd);
    c.ve(anh, cd);
    ben &= c.hopLe();
  }
  kiemTra(ben, "khong mat hat khi lac manh 20000 buoc");

  c.batDau(3);
  for (int i = 0; i < 100; i++) c.buoc(0, 0, NUOC);
  kiemTra(c.hopLe(), "trong luc bang 0 (nam ngang) khong loi");
  return loi != 0;
}
