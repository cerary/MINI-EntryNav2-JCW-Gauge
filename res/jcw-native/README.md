The native JCW and motorsport displays use compiled 4-bit coverage atlases for all labels and tabular numeric values, with no OEM fonts or runtime font loaders:

- `atlas.inc`: compiled from [Noto Sans SC](https://github.com/notofonts/noto-cjk) (SIL OFL 1.1, see `OFL.txt`) for Theme 0 (`JCW 圆环`, `src/jcw_draw.cpp`).
- `race_atlas.inc`: compiled from [Noto Sans SC](https://github.com/notofonts/noto-cjk) + [Barlow Condensed Bold](https://github.com/jpt/barlow) (SIL OFL 1.1, see `OFL.txt` and `make_race_atlas.py`) for Themes 1–3 (`BMW M4 GT4`, `F1 PCU-8D`, `WRC Rally1`, `src/jcw_themes.cpp`).

No `.ttf`/`.otf` font binaries are distributed in this repository. Both atlases are compiled directly into `libGaugeApp.so` and render onto a 1280×480 RGBA8888 canvas (with on-demand allocation and zero idle RAM when hidden).
