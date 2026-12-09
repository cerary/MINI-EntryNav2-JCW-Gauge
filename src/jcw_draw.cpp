// JCW RGBA8888 software display (1280x480 transparent canvas centered on MINI F56 physical ring).
#include "jcw_draw.hpp"
#include <math.h>
#include <stdio.h>
#include <string.h>
namespace jcw {
namespace {
typedef unsigned char Byte;
typedef unsigned Color;
const int width = 1280, height = 480, centerX = 542;
const Color white = 0xf3f4f5, grey = 0x929ba6, dim = 0x9ba4ae, track = 0x333a41, red = 0xff524f,
            green = 0x53d581, gold = 0xffd16f, mint = 0x68c9a3, ice = 0x5cc8f0;
const double kSteerSign = -1.0; // BMW CDS driving.steeringWheel.angle is +left / -right; canvas angles are +clockwise (right)
const double rad = 0.017453292519943295;
double lo(double a, double b) { return a < b ? a : b; }
double hi(double a, double b) { return a > b ? a : b; }
double sat(double x) { return hi(0, lo(1, x)); }
bool valid(const View &v, int i) { return v.ok[i] && v.v[i] > -1e12 && v.v[i] < 1e12; }
Color mix(Color a, Color b, double f) {
  unsigned out = 0;
  f = sat(f);
  for (int n = 0; n <= 16; n += 8) {
    int x = (a >> n) & 255, y = (b >> n) & 255;
    out |= unsigned(x + (y - x) * f + .5) << n;
  }
  return out;
}
// Packed 4-bit coverage glyphs, generated offline. See provenance below.
struct Glyph {
  unsigned code;
  int n, w, h, x, y, adv, start;
};
const Glyph *glyph(unsigned c, int n);
int mask(const Glyph &, int, int);
unsigned decode(const char *&p) {
  unsigned c = (Byte)*p++;
  if (c < 128)
    return c;
  int n = c >= 240 ? 3 : c >= 224 ? 2 : 1;
  c &= (1 << (6 - n)) - 1;
  while (n-- && (*p & 0xc0) == 0x80)
    c = (c << 6) | ((Byte)*p++ & 63);
  return c;
}
struct Canvas {
  Byte *rgb;
  int cx, cy, top, bottom;
  Canvas(Byte *data, int x, int y) : rgb(data), cx(x), cy(y), top(0), bottom(height) {}
  void pix(int x, int y, Color c, int a) {
    if (a <= 0 || x < 0 || x >= width || y < top || y >= bottom)
      return;
    Byte *p = rgb + 4 * (y * width + x);
    if (a >= 255 || p[3] == 0) {
      p[0] = (Byte)((c >> 16) & 255);
      p[1] = (Byte)((c >> 8) & 255);
      p[2] = (Byte)(c & 255);
      p[3] = (Byte)(a >= 255 ? 255 : a);
      return;
    }
    int sa = a, da = p[3], inv = 255 - sa;
    int outA = sa + (da * inv + 127) / 255;
    if (outA <= 0) return;
    for (int j = 0; j < 3; ++j) {
      int sc = (c >> (16 - 8 * j)) & 255;
      p[j] = (Byte)((sc * sa * 255 + p[j] * da * inv) / (outA * 255));
    }
    p[3] = (Byte)outA;
  }
  void arc(double r, double a, double b, Color c, double w, int alpha = 255) {
    if (a == b)
      return;
    if (b < a) {
      double t = a;
      a = b;
      b = t;
    }
    if (b - a > 180.001) {
      double m = (a + b) * .5;
      arc(r, a, m, c, w, alpha);
      arc(r, m, b, c, w, alpha);
      return;
    }
    const double sa = sin(a * rad), ca = cos(a * rad), sb = sin(b * rad), cb = cos(b * rad), ri = r - w * .5,
                 ro = r + w * .5;
    for (int y = (int)hi(top, floor(cy - ro - 1)); y < (int)lo(bottom, ceil(cy + ro + 1)); ++y) {
      double dy = y + .5 - cy, Y = dy * dy;
      if (Y >= (ro + .5) * (ro + .5))
        continue;
      int outer = (int)ceil(sqrt((ro + .5) * (ro + .5) - Y)),
          inner = (int)floor(sqrt(hi(0, (ri - .5) * (ri - .5) - Y)));
      for (int side = 0; side < 2; ++side) {
        int start = side ? inner : -outer, end = side ? outer : -inner;
        for (int i = start; i < end; ++i) {
          double dx = i + .5, q = dx * dx + Y, edge = lo(dy * ca - dx * sa, dx * sb - dy * cb);
          if (edge <= -.5)
            continue;
          double f = lo(edge, lo((q - ri * ri) / (2 * ri), (ro * ro - q) / (2 * ro))) + .5;
          pix(cx + i, y, c, (int)(alpha * sat(f)));
        }
      }
    }
  }
  void mark(double r, double a, double l, double h, Color c, double w, int alpha = 255) {
    double co = cos(a * rad), si = sin(a * rad);
    double x = cx + (r + (l + h) * .5) * co, y = cy + (r + (l + h) * .5) * si;
    double ex = fabs(co) * (h - l) * .5 + fabs(si) * w * .5 + 1,
           ey = fabs(si) * (h - l) * .5 + fabs(co) * w * .5 + 1;
    for (int j = (int)(y - ey); j <= y + ey; ++j)
      for (int i = (int)(x - ex); i <= x + ex; ++i) {
        double dx = i + .5 - x, dy = j + .5 - y,
               f = lo((h - l) * .5 - fabs(dx * co + dy * si), w * .5 - fabs(dy * co - dx * si));
        pix(i, j, c, (int)(alpha * sat(f + .5)));
      }
  }
  void dot(double x, double y, double r, Color c) {
    for (int j = (int)(y - r - 1); j <= y + r + 1; ++j)
      for (int i = (int)(x - r - 1); i <= x + r + 1; ++i) {
        double dx = i + .5 - x, dy = j + .5 - y;
        pix(i, j, c, (int)(255 * sat(r + .5 - sqrt(dx * dx + dy * dy))));
      }
  }
  void text(double x, double y, const char *s, int n, Color c = white, double rotation = 0) {
    int len = 0;
    for (const char *p = s; *p;) {
      const Glyph *g = glyph(decode(p), n);
      if (g)
        len += g->adv;
    }
    int pen = -len / 2;
    double co = cos(rotation * rad), si = sin(rotation * rad);
    while (*s) {
      const Glyph *g = glyph(decode(s), n);
      if (!g)
        continue;
      int left = pen + g->x, topG = g->y;
      pen += g->adv;
      if (!rotation) {
        for (int j = 0; j < g->h; ++j)
          for (int i = 0; i < g->w; ++i)
            pix((int)(x + .5) + left + i, (int)(y + .5) + topG + j, c, mask(*g, i, j));
      } else {
        int m = g->w + g->h + 3;
        for (int j = -m; j <= m; ++j)
          for (int i = -m; i <= m; ++i) {
            int u = (int)floor(i * co + j * si - left + .5), v = (int)floor(-i * si + j * co - topG + .5);
            if (u >= 0 && u < g->w && v >= 0 && v < g->h)
              pix((int)(x + .5) + i, (int)(y + .5) + j, c, mask(*g, u, v));
          }
      }
    }
  }
};
struct Number {
  char s[48];
  Number(const View &v, int i, int precision, const char *unit = "") {
    if (valid(v, i))
      snprintf(s, sizeof s, "%.*f%s", precision, v.v[i], unit);
    else
      strcpy(s, "—");
  }
};
Color temp(int k, double t) {
  const int stops[2][6] = {{60, 70, 85, 108, 115, 120}, {60, 70, 90, 115, 125, 135}};
  const unsigned cols[] = {0xf0f4f8, 0x94d4ff, 0x52d190, 0x52d190, 0xffb54d, 0xf94942};
  for (int i = 1; i < 6; ++i)
    if (t <= stops[k][i]) {
      double f = sat((t - stops[k][i - 1]) / (stops[k][i] - stops[k][i - 1]));
      return mix(cols[i - 1], cols[i], f * f * (3 - 2 * f));
    }
  return cols[5];
}
double sweep(double r) { return asin(lo(0.95, 222.0 / (r + 24.0))) / rad; }
// Keep ticks calibrated; carry active color through the horizontally clipped end.
void gauge(Canvas &p, const View &v, int id, int peak, double r, int side, bool pedal, double full, Color col,
           double hot) {
  const double tw = 40.0;
  double m = side < 0 ? 180 : 0, h = sweep(r), dir = id == 3 ? (side > 0 ? 1 : -1) : -side,
         a = pedal ? m : m - dir * h, b = m + dir * h,
         edge = asin(lo(0.995, (height * 0.5 + 12.0) / (r - tw * 0.5))) / rad;
  p.arc(r, pedal ? m : m - dir * edge, m + dir * edge, track, tw);
  if (valid(v, id) && v.v[id] > 0)
    p.arc(r, pedal ? a : m - dir * edge, v.v[id] >= full ? m + dir * edge : a + (b - a) * sat(v.v[id] / full), col, tw);
  p.arc(r + tw * 0.5 + 3, a + (b - a) * hot, b, red, 3);
  for (int i = 0; i <= 8; ++i)
    p.mark(r, a + (b - a) * i / 8, tw * 0.5 + 1, tw * 0.5 + 5, 0xffffff, 1);
  if (valid(v, id)) {
    double t = a + (b - a) * sat(v.v[id] / full);
    p.mark(r, t, -(tw * 0.5 + 1), tw * 0.5 + 1, 0x15171a, 7);
    p.mark(r, t, -(tw * 0.5 + 1), tw * 0.5 + 1, white, 4);
  }
  if (valid(v, peak))
    p.mark(r, a + (b - a) * sat(v.v[peak] / full), tw * 0.5 + 3, tw * 0.5 + 11, gold, 4);
}
void label(Canvas &p, const View &v, int id, int x, const char *title, const char *unit) {
  p.text(x, p.cy - 36, title, 15, grey);
  p.text(x, p.cy + 2, Number(v, id, 0).s, 35);
  p.text(x, p.cy + 36, unit, 12, grey);
}
void home(Canvas &p, const View &v) {
  static const Color palette[] = {0x569de3, 0x55b6d3, 0x45bcab, 0x86b765,
                                  0xd0ad54, 0xdc9459, 0xaa83cb, 0x8988db};
  // Full 1280x480 virtual content area (MINI HmiMain3D scales by 0.896x);
  // strictly concentric 40px rings r=280/396/512/628 (uniform dr=116) around cx=542.
  p.top = 0;
  p.bottom = height;
  // Left 2 rings: Coolant (r=396), Oil Temp (r=280) — exact mirror of Right Ring 1 & Ring 2.
  gauge(p, v, 0, 14, 396, -1, false, 130, temp(0, valid(v, 0) ? v.v[0] : 0), 120. / 130);
  gauge(p, v, 1, 15, 280, -1, false, 150, temp(1, valid(v, 1) ? v.v[1] : 0), .9);
  // Right Ring 1 (r=280): Gear
  int gear = valid(v, 4) && v.v[4] >= 1 && v.v[4] <= 12 ? (int)v.v[4] : 0;
  const char *names[] = {"—", "N", "R", "P", "D", "D1", "D2", "D3", "D4", "D5", "D6", "D7", "D8"};
  Color col = gear >= 5   ? palette[gear - 5]
              : gear == 3 ? 0x606975
              : gear == 2 ? 0xc48370
              : gear      ? 0x879398
                          : track;
  p.arc(280, 76, -76, col, 40);
  if (gear >= 5) {
    double a = sweep(280) * (1 - 2. * (gear - 5) / 7);
    p.arc(280, a - 3.5, a + 3.5, 0xffffff, 40);
  }
  // Right Ring 2 (r=396): Split Throttle (upper green) / Brake (lower red)
  gauge(p, v, 2, 16, 396, 1, true, 100, green, .87);
  gauge(p, v, 3, 17, 396, 1, true, 1, red, .87);
  // Right Ring 3 (r=512): Torque (0..360 Nm for B48 JCW); Right Ring 4 (r=628): Power (0..170 kW)
  gauge(p, v, 6, 18, 512, 1, false, 360, 0xe37b6c, .87);
  gauge(p, v, 7, 19, 628, 1, false, 170, 0xbec7ce, .87);

  // Symmetric labels centered cleanly in the concentric 76px gaps (accounting for 5px outward ticks)
  label(p, v, 0, p.cx - 457, "冷却液", "°C");
  label(p, v, 1, p.cx - 340, "机油", "°C");
  p.text(p.cx + 338, p.cy - 44, "挡位", 15, grey);
  p.text(p.cx + 338, p.cy + 1, names[gear], 35, gear ? col : grey);
  int hint = valid(v, 5) && v.v[5] == 1 ? 1 : valid(v, 5) && v.v[5] == 2 ? 2 : 0;
  p.text(p.cx + 338, p.cy + 40, hint == 1 ? "↑ 升挡" : hint == 2 ? "↓ 降挡" : "—", 17, hint ? gold : grey);

  p.text(p.cx + 456, p.cy - 68, "油门", 15, green);
  p.text(p.cx + 456, p.cy - 34, Number(v, 2, 0, "%").s, 25);
  p.text(p.cx + 456, p.cy + 34, "制动", 15, red);
  p.text(p.cx + 456, p.cy + 68, valid(v, 3) ? (v.v[3] > 0 ? "作用" : "释放") : "—", 20);

  label(p, v, 6, p.cx + 572, "扭矩", "N·m");
  label(p, v, 7, p.cx + 688, "功率", "kW");

  const double radius = 178, grid = 16.0;
  bool live = valid(v, 8) && valid(v, 9), clock = valid(v, 37);
  double now = clock ? v.v[37] : 0, dx = 0, dy = 0, g = 0;
  static double stamp[21][21], previous;
  static bool seen[21][21];
  if (!clock || now < previous)
    memset(seen, 0, sizeof seen);
  previous = now;
  if (live) {
    double x = v.v[8], y = v.v[9];
    g = sqrt(x * x + y * y);
    double scale = radius / hi(1.5, g);
    dx = -x * scale;
    dy = y * scale;
    if (clock) {
      int i = (int)floor(dx / grid + .5) + 10, j = (int)floor(dy / grid + .5) + 10;
      if (i >= 0 && i < 21 && j >= 0 && j < 21) {
        seen[j][i] = true;
        stamp[j][i] = now;
      }
    }
  }
  for (int j = -10; j <= 10; ++j)
    for (int i = -10; i <= 10; ++i) {
      double x = i * grid, y = j * grid, d = sqrt(x * x + y * y);
      if (d > radius || (y < -95 && fabs(x) < 82))
        continue;
      int base = (int)(95 - 80 * pow(d / radius, 1.5) + .5);
      double f = seen[j + 10][i + 10] ? sat(1 - (now - stamp[j + 10][i + 10]) / 10) : 0;
      p.dot(p.cx + x, p.cy + y, 2.0 + 1.3 * f, mix(base * 0x10101, 0xe77980, f));
    }
  const int ends[] = {306, 344, 16, 74, 106, 164, 196, 234};
  for (int i = 0; i < 8; i += 2) {
    p.arc(212, ends[i], ends[i + 1], 0xd9d6dd, 3.4);
    p.mark(212, ends[i], -10, 0, 0xd9d6dd, 3.4);
    p.mark(212, ends[i + 1], -10, 0, 0xd9d6dd, 3.4);
  }
  for (int i = 0; i < 4; ++i) {
    char s[50];
    snprintf(s, sizeof s, "%s%s", Number(v, 10 + i, 2).s, i == 0 ? "g MAX" : "");
    int n = 0;
    const char *q = s;
    while (*q) {
      decode(q);
      ++n;
    }
    q = s;
    for (int j = 0; j < n; ++j) {
      const char *start = q;
      decode(q);
      char one[5] = {0};
      memcpy(one, start, q - start);
      double a = -90 + i * 90 + (i == 2 ? -1 : 1) * (j - (n - 1) * .5) * 2.7;
      p.text(p.cx + 203 * cos(a * rad), p.cy + 203 * sin(a * rad), one, 14, 0xd8d6dc, a + (i == 2 ? -90 : 90));
    }
  }
  p.text(p.cx, p.cy - 130, "G - F O R C E", 18);
  char magnitude[48];
  if (live)
    snprintf(magnitude, sizeof magnitude, "%.2f g", g);
  else
    strcpy(magnitude, "—");
  p.text(p.cx, p.cy - 104, magnitude, 17, grey);
  if (live)
    p.dot(p.cx + dx, p.cy + dy, 7.2, white);
}
void bandRange(Canvas &p, const View &v, int id, int side, double r, double loV, double hiV, Color col) {
  const double tw = 44.0;
  int m = side < 0 ? 180 : 0;
  double h = asin(lo(0.95, 222.0 / (r + 24.0))) / rad,
         e = asin(lo(0.995, (height * 0.5 + 12.0) / (r - tw * 0.5))) / rad,
         a = m + side * h, b = m - side * h;
  p.arc(r, m - e, m + e, track, tw);
  if (valid(v, id)) {
    double f = sat((v.v[id] - loV) / (hiV - loV));
    double t = a + (b - a) * f;
    if (f > 0.005) p.arc(r, m + side * e, f >= 1.0 ? m - side * e : t, col, tw);
    p.mark(r, t, -(tw * 0.5 - 1), tw * 0.5 - 1, white, 4);
  }
}
void band(Canvas &p, const View &v, int id, int side, double r, double full, Color col) {
  bandRange(p, v, id, side, r, 0.0, full, col);
}
void group(Canvas &p, const View &v, int id, int x, const char *title, const char *unit, int dec, int numSize = 43) {
  p.text(x, p.cy - 46, title, 18, dim);
  p.text(x, p.cy + 2, Number(v, id, dec).s, numSize);
  p.text(x, p.cy + 48, unit, 15, dim);
}
void watermark(Canvas &p) {
  p.text(p.cx + 506, height - 22, "Open Source · Built by TAO", 12, 0x6b747e);
}
void secondary(Canvas &p, const View &v, bool trip) {
  p.top = 0;
  p.bottom = height;
  if (trip) {
    band(p, v, 20, -1, 434, 44, mix(0xf1a14f, 0x60cba6, valid(v, 20) ? (v.v[20] - 5) / 12 : 0));
    band(p, v, 21, -1, 286, 600, mix(0xeeb05c, 0x6dcabb, valid(v, 21) ? (v.v[21] - 60) / 130 : 0));
    band(p, v, 22, 1, 286, 16, mix(0x6fc9b7, 0xe7ab67, valid(v, 22) ? (v.v[22] - 7) / 6 : 0));
    band(p, v, 23, 1, 434, 44, 0x7eb1d2);
  } else {
    band(p, v, 32, -1, 434, 8, 0x70c4ce);
    band(p, v, 33, -1, 286, 10, 0x6ca7d9);
    band(p, v, 34, 1, 286, 60, 0xdc936e);
    band(p, v, 35, 1, 434, 24, 0xb09bd3);
  }
  p.arc(182, 0, 360, 0x2d343a, 3);
  for (int j = 0; j < 60; ++j) {
    int l = j % 5 ? 2 : 5;
    p.mark(171, j * 6, -l, l, j % 5 ? 0x505860 : white, j % 5 ? 1 : 2);
  }
  if (trip) {
    group(p, v, 20, p.cx - 498, "剩余油量", "L", 0);
    group(p, v, 21, p.cx - 360, "预计续航", "km", 0);
    group(p, v, 22, p.cx + 360, "本次平均", "L/100 km", 1);
    group(p, v, 23, p.cx + 506, "已耗燃油", "L", 1);
    bool idle = valid(v, 28) && v.v[28] < 5;
    int rate = idle ? 25 : 24;
    p.text(p.cx, p.cy - 120, "FUEL  /  TRIP", 16, mint);
    p.text(p.cx, p.cy - 82, "瞬时油耗", 23);
    p.text(p.cx, p.cy - 16, Number(v, rate, 1).s, 73);
    p.text(p.cx, p.cy + 38, idle ? "L/h" : "L/100 km", 20, dim);
    p.text(p.cx, p.cy + 82, "近 5 分钟", 13, dim);
    for (int i = 0; i < 30; ++i)
      if (v.historyOk[i] && v.history[i] >= 0 && v.history[i] < 1e12) {
        int h = (int)(1 + 30 * sat(v.history[i] / 20));
        for (int y = p.cy + 130 - h; y < p.cy + 130; ++y)
          for (int x = 0; x < 3; ++x)
            p.pix(p.cx - 74 + 5 * i + x, y, i == 29 ? white : mint, 255);
      }
    char time[32] = "—", footer[128];
    if (valid(v, 27) && v.v[27] >= 0 && v.v[27] < 1e8) {
      int m = (int)v.v[27];
      snprintf(time, sizeof time, "%02d:%02d", m / 60, m % 60);
    }
    snprintf(footer, sizeof footer, "本次里程 %s · 时长 %s", Number(v, 26, 1, " km").s, time);
    p.text(p.cx, height - 22, footer, 17, dim);
    if (valid(v, rate))
      p.arc(182, 138, 138 + 264 * sat(v.v[rate] / (idle ? 4 : 20)), mint, 4);
  } else {
    group(p, v, 32, p.cx - 498, "60–100", "s  ·  km/h", 1);
    group(p, v, 33, p.cx - 360, "80–120", "s  ·  km/h", 1);
    group(p, v, 34, p.cx + 360, "100–0 制动", "m", 1);
    group(p, v, 35, p.cx + 506, "¼ 英里", "s", 1);
    int status = valid(v, 36) && v.v[36] >= 0 && v.v[36] < 5 ? (int)v.v[36] : 0;
    bool running = status == 2 && valid(v, 29);
    bool showLast = !running && status > 1 && valid(v, 30);
    const char *state = running ? "计时中" : showLast ? "上次成绩" : status ? "待测" : "无数据";
    p.text(p.cx, p.cy - 118, "JCW  /  PERFORMANCE", 15, 0xec7168);
    p.text(p.cx, p.cy - 66, "0–100 km/h", 29);
    p.text(p.cx, p.cy + 8, running ? Number(v, 29, 1).s : showLast ? Number(v, 30, 1).s : "—", 76);
    char line[80];
    snprintf(line, sizeof line, "%s  /  s", state);
    p.text(p.cx, p.cy + 62, line, 16, dim);
    snprintf(line, sizeof line, "最佳  %s", Number(v, 31, 1, " s").s);
    p.text(p.cx, p.cy + 110, line, 23, valid(v, 31) ? 0xffcc73 : dim);
    if (running && valid(v, 28))
      p.arc(182, -90, -90 + 360 * sat(v.v[28] / 100), 0xec7168, 4);
    p.text(p.cx, height - 20, "0–100 原厂参考 6.1 s   /   非本车成绩", 14, dim);
  }
  watermark(p);
}
Color extTempCol(double t) {
  if (t <= 10) return mix(0x5ab9f5, 0x64d0b8, (t + 10) / 20.0);
  if (t <= 28) return mix(0x64d0b8, 0xe8b55d, (t - 10) / 18.0);
  return mix(0xe8b55d, 0xee6d5c, (t - 28) / 14.0);
}
Color intTempCol(double t) {
  if (t <= 22) return mix(0x5ec6e6, 0x68c9a3, (t - 10) / 12.0);
  return mix(0x68c9a3, 0xe9ae5c, (t - 22) / 14.0);
}
Color evapCol(double t) {
  if (t <= 12) return mix(0x3ec5ff, 0x5cc8f0, (t - 2) / 10.0);
  return mix(0x5cc8f0, 0x7c97b2, (t - 12) / 18.0);
}
Color batCol(double b) {
  if (b <= 50) return mix(0xef5a52, 0xe8a84f, (b - 25) / 25.0);
  if (b <= 75) return mix(0xe8a84f, 0x57d18c, (b - 50) / 25.0);
  return 0x57d18c;
}
void vehicle(Canvas &p, const View &v) {
  p.top = 0;
  p.bottom = height;
  bandRange(p, v, 39, -1, 434, -20.0, 50.0, valid(v, 39) ? extTempCol(v.v[39]) : track);
  bandRange(p, v, 40, -1, 286,   0.0, 50.0, valid(v, 40) ? intTempCol(v.v[40]) : track);
  bandRange(p, v, 41,  1, 286,   0.0, 45.0, valid(v, 41) ? evapCol(v.v[41])    : track);
  bandRange(p, v, 42,  1, 434,   0.0,100.0, valid(v, 42) ? batCol(v.v[42])     : track);

  p.arc(182, 0, 360, 0x2d343a, 3);
  for (int j = 0; j < 60; ++j) {
    int l = j % 5 ? 2 : 5;
    p.mark(171, j * 6, -l, l, j % 5 ? 0x505860 : white, j % 5 ? 1 : 2);
  }
  p.mark(182, -90, -5, 5, white, 2.5);

  bool hasSteer = valid(v, 38);
  double steer = hasSteer ? kSteerSign * v.v[38] : 0.0;
  Color rimCol = hasSteer ? 0x3a4452 : 0x252b34;
  Color spokeCol = hasSteer ? 0x313a46 : 0x1f242c;
  p.arc(146, 0, 360, rimCol, 11, 220);
  p.arc(146, 0, 360, 0x4f5c6e, 1.5, hasSteer ? 160 : 80);
  p.mark(129, steer + 0.0,   -12, 13, spokeCol, 12, 220);
  p.mark(129, steer + 180.0, -12, 13, spokeCol, 12, 220);
  p.mark(129, steer + 82.0,  -12, 13, spokeCol, 7, 220);
  p.mark(129, steer + 98.0,  -12, 13, spokeCol, 7, 220);
  p.arc(146, -90 + steer - 4.5, -90 + steer + 4.5, hasSteer ? red : 0x693437, 12, 255);

  if (hasSteer && fabs(steer) >= 1.0) {
    double sweepDeg = 165.0 * sat(fabs(steer) / 500.0);
    double endA = steer < 0 ? (-90.0 - sweepDeg) : (-90.0 + sweepDeg);
    p.arc(182, -90.0, endA, ice, 5);
    p.mark(182, endA, -5, 5, white, 3);
  }

  group(p, v, 39, p.cx - 498, "车外温度", "°C", 1, 35);
  group(p, v, 40, p.cx - 360, "车内温度", "°C", 1, 35);
  group(p, v, 41, p.cx + 360, "蒸发箱",   "°C", 0, 43);
  group(p, v, 42, p.cx + 506, "12V 电瓶", "%",  0, 43);

  p.text(p.cx, p.cy - 98, "JCW  /  VEHICLE", 15, ice);
  p.text(p.cx, p.cy - 66, "方向盘转角", 20, 0xd9e0e8);
  char degBuf[32];
  if (hasSteer) snprintf(degBuf, sizeof degBuf, "%.0f°", fabs(steer));
  else strcpy(degBuf, "—");
  p.text(p.cx + (hasSteer ? 8 : 0), p.cy - 4, degBuf, 73, hasSteer ? white : dim);

  const char *dirTxt = "EPS 待机";
  Color dirCol = dim;
  if (hasSteer) {
    if (fabs(steer) < 2.0) { dirTxt = "回正"; dirCol = 0x7ad6b0; }
    else if (steer < 0)    { dirTxt = "← 左打"; dirCol = ice; }
    else                   { dirTxt = "右打 →"; dirCol = ice; }
  }
  p.text(p.cx, p.cy + 52, dirTxt, 20, dirCol);

  const char *engTxt = "发动机  —";
  Color engCol = dim;
  if (valid(v, 43)) {
    int st = (int)(v.v[43] + 0.5);
    if (st == 2)      { engTxt = "发动机  运行中"; engCol = green; }
    else if (st == 1) { engTxt = "发动机  启动中"; engCol = gold; }
    else              { engTxt = "发动机  已熄火"; engCol = dim; }
  }
  p.text(p.cx, p.cy + 94, engTxt, 17, engCol);

  char fFuel[32] = "—", fSpd[32] = "—", footer[128];
  if (valid(v, 44)) snprintf(fFuel, sizeof fFuel, "%.1f L/100km", v.v[44]);
  if (valid(v, 45)) snprintf(fSpd,  sizeof fSpd,  "%.1f km/h", v.v[45]);
  snprintf(footer, sizeof footer, "均耗 %s · 均速 %s", fFuel, fSpd);
  p.text(p.cx, height - 22, footer, 14, dim);
  watermark(p);
}
} // anonymous namespace
void draw(int screen, const View &v, unsigned char *rgb) {
  if (!rgb)
    return;
  memset(rgb, 0, (size_t)width * height * 4);
  bool homeScreen = screen == 0 || screen == 10;
  Canvas p(rgb, centerX, height / 2);
  if (homeScreen)
    home(p, v);
  else if (screen == 2 || screen == 15 || screen == 3 || screen == 16)
    secondary(p, v, screen == 2 || screen == 15);
  else if (screen == 4 || screen == 17)
    vehicle(p, v);
}
namespace {
#include "../res/jcw-native/atlas.inc"
const Glyph *glyph(unsigned code, int n) {
  int low = 0, high = sizeof glyphs / sizeof *glyphs;
  while (low < high) {
    int mid = low + (high - low) / 2;
    const Glyph &g = glyphs[mid];
    if (g.n < n || (g.n == n && g.code < code))
      low = mid + 1;
    else if (g.n == n && g.code == code)
      return &g;
    else
      high = mid;
  }
  return 0;
}
int mask(const Glyph &g, int x, int y) {
  int i = g.w * y + x, a = coverage[g.start + i / 2];
  return ((i & 1) ? a & 15 : a >> 4) * 17;
}
} // namespace
} // namespace jcw
