#ifndef JCW_DRAW_HPP
#define JCW_DRAW_HPP
namespace jcw {
// Compact RGBA8888 (transparent background), row stride 1280*4; caller owns 1280*480*4 bytes.
// Use one serialized render thread. No vehicle, graphics or font-library dependencies.
struct View {
  enum { Boost = 48, Target, Peak, BoostEnabled, Count };
  double v[Count];
  bool ok[Count];
  double history[30];
  bool historyOk[30];
};
// v[37] = monotonic seconds; v[38..45] = Vehicle Status page (steer, tempExt, tempInt, evap, battery, engStatus, bcFuel, bcSpeed);
// v[46..47] = Engine RPM & session peak RPM (Home page); history = oldest to newest 10-second L/100 km buckets.
void draw(int screen, const View &, unsigned char *rgb);
// Releases the active page's cached static 3D backdrop (~2.4 MB) when hidden or finalizing.
void releaseCache();
} // namespace jcw
#endif
