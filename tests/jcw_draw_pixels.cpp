// Standalone offline pixel checks. Build with src/jcw_draw.cpp and -I src.
// An optional argument writes 3 fixture PPMs to the current (scratch) directory.
#include "../src/jcw_draw.hpp"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
namespace {
const int bytes = 1280 * 480 * 3;
unsigned char a[bytes], b[bytes];
unsigned pixel(const unsigned char *p, int x, int y) {
  p += 3 * (1280 * y + x);
  return (unsigned(p[0]) << 16) | (p[1] << 8) | p[2];
}
void set(jcw::View &v, int i, double value) {
  v.ok[i] = true;
  v.v[i] = value;
}
} // namespace
int main(int argc, char **) {
  jcw::View v = {};
  const int ids[] = {0, 2, 3}, aliases[] = {10, 15, 16};
  for (int k = 0; k < 3; ++k) {
    jcw::draw(ids[k], v, a);
    jcw::draw(aliases[k], v, b);
    assert(!memcmp(a, b, bytes));
    assert(pixel(a, 0, 0) == 0x090a0c);
  }
  // Nonzero readings color the clipped tail; zero and missing keep it neutral.
  set(v, 0, 0);
  jcw::draw(0, v, a);
  assert(pixel(a, 136, 459) == 0x333a41);
  set(v, 0, 130);
  jcw::draw(0, v, a);
  assert(pixel(a, 136, 459) == 0xf94942);
  assert(pixel(a, 90, 239) == 0xf94942);
  assert(pixel(a, 136, 465) == 0x090a0c);
  // Zero and absent produce different marks but neither paints a filled band.
  jcw::View t = {};
  jcw::draw(2, t, b);
  set(t, 20, 0);
  jcw::draw(2, t, a);
  assert(memcmp(a, b, bytes));
  assert(pixel(a, 133, 240) == 0x333a41);
  set(t, 20, 44);
  jcw::draw(2, t, a);
  assert(pixel(a, 133, 240) == 0x60cba6);
  // Only valid 10 s bins draw; an observed zero is a one-pixel bar.
  t.historyOk[0] = t.historyOk[29] = true;
  t.history[0] = 0;
  t.history[29] = 20;
  jcw::draw(2, t, a);
  assert(pixel(a, 566, 362) == 0x68c9a3);
  assert(pixel(a, 571, 362) == 0x090a0c);
  assert(pixel(a, 711, 331) == 0xf3f4f5);
  // Moving off the origin leaves a pink trail which disappears after 10 real seconds.
  set(v, 8, 0);
  set(v, 9, 0);
  set(v, 37, 3);
  jcw::draw(0, v, a);
  set(v, 8, .6);
  set(v, 37, 3.1);
  jcw::draw(0, v, a);
  unsigned fresh = pixel(a, 640, 239);
  set(v, 37, 8);
  jcw::draw(0, v, b);
  unsigned fading = pixel(b, 640, 239);
  set(v, 37, 13.1);
  jcw::draw(0, v, a);
  assert(fresh > fading && fading > pixel(a, 640, 239) && pixel(a, 640, 239) == 0x5f5f5f);
  // A run may stay active after 100 km/h until the quarter-mile result arrives.
  jcw::View perf = {};
  set(perf, 36, 2);
  set(perf, 30, 6.4);
  jcw::draw(3, perf, a);
  set(perf, 36, 3);
  jcw::draw(3, perf, b);
  assert(!memcmp(a, b, bytes));
  if (argc > 1) {
    double vals[] = {100,  105, 82,  .25, 7,   1,   250, 102, .36,  .43,  .22, .52, .6,
                     .45,  110, 108, 93,  .61, 281, 130, 34,  386,  8.2,  2.1, 7.8, .8,
                     25.6, 36,  74,  4.2, 6.4, 6.2, 3.2, 4.1, 35.8, 14.6, 2,   100};
    for (unsigned i = 0; i < sizeof(vals) / sizeof(*vals); ++i)
      set(v, i, vals[i]);
    for (int i = 0; i < 30; ++i) {
      v.historyOk[i] = i % 9 != 0;
      v.history[i] = 3 + (i * 7) % 15;
    }
    for (int k = 0; k < 3; ++k) {
      jcw::draw(ids[k], v, a);
      char name[32];
      snprintf(name, sizeof name, "native-%d.ppm", k);
      FILE *fp = fopen(name, "wb");
      assert(fp);
      fprintf(fp, "P6\n1280 480\n255\n");
      assert(fwrite(a, 1, bytes, fp) == bytes);
      assert(!fclose(fp));
    }
  }
  puts("OK: screen aliases, arc origin/clip, missing vs zero, history gaps, G-trail expiry, post-100 timing");
}
