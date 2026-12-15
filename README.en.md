# MINI EntryNav2 JCW Panoramic Sport Gauge (`MINI-EntryNav2-JCW-Gauge`)

**Language / 语言：** [简体中文](README.md) | [English](README.en.md)

> **If this project helped or inspired you, please consider giving it a Star ⭐!**
>
> **Sister Project**: Looking for native CarPlay turn-by-turn navigation on the factory optical windshield HUD? Check out **[MINI EntryNav2 CarPlay → OEM Optical MOST HUD](https://github.com/cerary/mini-entrynav2-carplay-hud)** — both plugins have been co-tested long-term on the same 2021 MINI F56 JCW with zero conflicts.
>
> **License & Upstream Attribution**: Built on the BMW RHMI `PluginApp` framework glue from [MGD4096/Gauge-App-for-NBTEvo-and-EntryNav2](https://github.com/MGD4096/Gauge-App-for-NBTEvo-and-EntryNav2), this repository **completely rewrites the UI renderer into a concentric native C++ RGBA gauge tailored for MINI F56 JCW, re-calibrates telemetry against live F56 B48 bus captures, hardens background idle/CPU/eMMC load, and introduces an offline Zig + `llvm-ifs` toolchain**. Licensed under **[PolyForm Noncommercial License 1.0.0](https://polyformproject.org/licenses/noncommercial/1.0.0/)** (noncommercial use only — **strictly no commercial use**); compiled glyph atlas follows SIL Open Font License 1.1 (see [res/jcw-native/OFL.txt](res/jcw-native/OFL.txt)).

A native **MINI F56 JCW** sport instrumentation `PluginApp` (`libGaugeApp.so`) running directly inside EntryNav2's `HmiMain3D` process. Reads **26+ live vehicle telemetry fields** straight from BMW's **CDS (Car Data Service)** bus: **zero external hardware, no OBD dongle, and runs natively without occupying CarPlay**.

> **🚗 Vehicle Compatibility & Prerequisites (Read First)**:
> - The concentric arc geometry (`centerX = 542` aligned with the F56 circular display), brake deceleration fusion, B48 fuel pulse factor, steering sign calibration, and 4-page Chinese UI were **developed, calibrated, and car-verified on a 2021 MINI F56 JCW (EntryNav2 ARMv7 Linux 3.12.25, firmware `202005181837`, 1280×480 display)**.
> - Extracting head-unit libraries for cross-linking and deploying plugins **strictly requires existing `root` SSH access over ENET** on your EntryNav2 head unit. **This repository does NOT provide any tools, keys, or instructions for unlocking SSH access.**
> - Source-only repository: proprietary OEM libraries (`runtime.tar`, `lib*Framework.A.so`) and companion Android APKs are excluded.

---

## 1. Real-Vehicle Night Photos & Feature Overview

### 1. Real-Vehicle Cockpit Shots (Concentric Arcs Aligned with the MINI LED Ring)

| 01 · Sport Monitor (`JCW Gauge`) | 02 · Fuel & Trip (`油耗与行程`) |
| :---: | :---: |
| ![01 Sport Monitor](docs/images/realcar-01-sport.jpg) | ![02 Fuel & Trip](docs/images/realcar-02-fuel-trip.jpg) |

| 03 · Performance Timer (`性能计时`) | 04 · Vehicle Status (`车辆状态`) |
| :---: | :---: |
| ![03 Performance Timer](docs/images/realcar-03-performance.jpg) | ![04 Vehicle Status](docs/images/realcar-04-vehicle.jpg) |

### 2. Complete 4-Page Feature Poster (26+ Live Telemetry Metrics)

![JCW Gauge 4-Page Feature Overview](docs/images/jcw-gauge-poster.png)

---

## 2. Key Highlights & Deep Refactoring Over Upstream

### 1. Custom Native C++ Concentric RGBA Software Renderer
- **Zero Static Frame Packs**: Replaces upstream tiled frame packs (`GaugeApp_frames.bin`) with a custom C++98 software renderer ([src/jcw_draw.cpp](src/jcw_draw.cpp) + [src/jcw_png.hpp](src/jcw_png.hpp)) drawing anti-aliased concentric arcs, smooth temperature color ramps, golden peak tick marks, 2D G-force trail plots, and a live rotating steering wheel on a `1280×480` transparent RGBA canvas.
- **Centered on MINI's Physical Ring**: Concentric arc radii are centered at `centerX = 542` to visually align with the MINI F56 circular bezel and ambient LED ring.
- **Compiled Chinese/CJK Glyph Atlas**: Uses an offline 4-bit coverage atlas ([res/jcw-native/atlas.inc](res/jcw-native/atlas.inc)) rasterized from Noto Sans SC Regular — zero runtime font loading and crisp CJK rendering regardless of head-unit font sets.

### 2. Real-Vehicle Telemetry Calibration on 2021 MINI F56 JCW (B48)
Every sensor mapping was verified and tuned against live F56 EntryNav2 CDS captures:
- **Brake Contact + Longitudinal Deceleration Fusion** ([src/render.cpp](src/render.cpp)): On EntryNav2 F56, `driving.brakeContact` is a coarse contact byte (a light tap jumps straight to `16 / 20 / 23`). We normalize stationary contact and dynamically modulate active braking while moving using real longitudinal deceleration (`0.08g ~ 0.85g`), producing smooth, realistic brake arcs with peak hold.
- **Steering Wheel Angle Sign Calibration** ([src/jcw_draw.cpp](src/jcw_draw.cpp)): BMW CDS `driving.steeringWheel.angle` uses `+left / -right`, whereas canvas rotation is clockwise-positive. Calibrated `kSteerSign = -1.0` so spokes, 12-o'clock red marker, outer blue sweep arc, and `← 左打 / 回正 / 右打 →` labels match real wheel movement 1:1.
- **Cold-Start Oil Placeholder Filtering** ([src/cds_values.hpp](src/cds_values.hpp)): Filters EntryNav2's placeholder `oil = 0` when the oil sensor has not reported yet (avoiding false `0°C` readings).
- **Instant B48 Fuel Consumption + Tank Auto-Calibration** ([src/drive_stats.hpp](src/drive_stats.hpp)): Ships with a sensible B48 default injector pulse factor (`1.0 μL/step`) for immediate live fuel readout from mile zero, while automatically refining calibration against tank-level deltas (≥ 8 L) and persisting to `fuel-cal.txt`.
- **Speed-Derived Longitudinal G Fallback**: Automatically computes smoothed longitudinal acceleration from `driving.speedActual` whenever `driving.acceleration.longitudinal` reports the invalid sentinel `65535.00`.

### 3. Production-Grade Low-Load Architecture (`JCW-1.0.3`, 50+ Min Car-Verified)
Because `libGaugeApp.so` runs directly inside `HmiMain3D` on a dual-core Cortex-A15, `JCW-1.0.3` minimizes CPU, memory, and eMMC impact:
- **Strict Zero-Background Rendering**: Parses both `menuTitle` and `appType` (string or integer) from `hmi.graphicalContext`. Switching to CarPlay, Reverse Camera, OEM menus, `OPTION`, or `MINI Connected` immediately switches to `kVisOther` (**0 draws, 0 PNG encodes, 0 Etch calls**) and backs off the timer to a lightweight `500 ms` (2 Hz) idle check.
- **5 FPS Active Cadence (`200 ms`) + Display-Resolution Quantization**: Matches OEM CDS telemetry cadence, quantizes comparison snapshots to visible display precision to suppress sub-pixel jitter redraws, and throttles G-trail fade to `4 s` / `400 ms`.
- **Persistent `zlib` Stream Reuse**: [src/jcw_png.hpp](src/jcw_png.hpp) keeps a single `z_stream` via `deflateReset()` (`jcw::Encoder`), eliminating ~256 KB per-frame `malloc/free` churn inside `HmiMain3D`.
- **Staggered Boot & Non-Blocking Persistence**: `onInit()` renders only the Home preview (`page 0`) during boot peak; periodic stats saves run every `300 s` via atomic `tmp → rename` without blocking `HmiMain3D` on `fsync()` (`settings.txt`, `app-guard`, and `onFinalize` retain `fsync()`).
- **Built-in Safety Guards**: `app-guard` auto-disables after 3 crashes within 120s, and `/var/local/data/GaugeApp/app.disable` provides a zero-uninstall kill switch without touching read-only `/`.

### 4. Reproducible Offline Cross-Build Toolchain (Zig + `llvm-ifs`)
- Compiles ARMv7 hard-float (`arm-linux-gnueabihf.2.15`, `cortex_a15+neon`) directly via [toolchain/jcw_arm.py](toolchain/jcw_arm.py) against your head unit's `runtime.tar` with no legacy Ubuntu 12.04 Docker container required, verifying all **67 strong dynamic imports** (12 BMW framework symbols + `Runnable` vtable).

---

## 3. Detailed Breakdown of the 4 Pages

Accessible under **MINI Connected → JCW Gauge** with full iDrive rotary controller and touchscreen support; press the physical **`OPTION`** button (or open Settings) to switch between pages:

1. **Page 1 · Sport Monitor (`JCW Gauge`)**: Coolant & oil temperatures (dynamic cold/warm/hot color ramps + peak ticks), 2D G-Force meter (live dot, decaying trail, 4-way max G), gear & shift advisor (`P/R/N/D1–D8`), throttle % + peak, fused brake intensity + peak, live torque (`0–360 N·m`) + peak, and live power (`0–170 kW`) + peak.
2. **Page 2 · Fuel & Trip (`油耗与行程`)**: Live fuel consumption (`L/100km` moving, auto-switches to `L/h` at idle), 5-minute 30-bar fuel history chart, tank level (L), estimated range (km), trip average consumption, fuel consumed (L), trip distance & elapsed time, plus automatic tank-level fuel calibration.
3. **Page 3 · Performance Timer (`性能计时`)**: Live `0–100 km/h` sprint timer with progress halo & best run (with F56 JCW 6.1s factory reference), `60–100 km/h` and `80–120 km/h` rolling acceleration timers, `100–0 km/h` braking distance (m), and `1/4 mile` (400 m) drag timer.
4. **Page 4 · Vehicle Status (`车辆状态`)**: Live 3-spoke steering wheel angle simulator (synced 12-o'clock red marker, outer blue sweep arc, exact degrees, `← 左打 / 回正 / 右打 →`), engine state (Running / Cranking / Off), exterior & interior temperatures (`0.1°C`), A/C evaporator temperature, 12V battery charge % (low-charge alert color), and factory trip-computer average fuel/speed footer.

---

## 4. Installation & Building (Prebuilt Package / Build from Source)

> **⚠️ Safety Rule**: **Never power off the ignition while `/` is mounted `rw`.** Always confirm `ro` in `/proc/mounts` after installing before rebooting.

### Option A: Prebuilt Release Package (No Compilation Required)

End users on a matching head unit can download the ready-to-install **`GaugeApp-JCW-v1.0.3-EntryNav2-1280x480.tar`** directly from **[GitHub Releases](https://github.com/cerary/MINI-EntryNav2-JCW-Gauge/releases/latest)** (includes `install.sh`, `uninstall.sh`, and `FILES` integrity manifest; zero proprietary OEM libraries):

> **⚠️ Firmware Compatibility Note**: The prebuilt package was compiled and car-verified on a **2021 MINI F56 JCW (EntryNav2 1280×480 / firmware `202005181837` / `eglibc 2.15`)**. **If your head unit firmware, hardware variant, or screen resolution differs, building from source (Option B below) against your own head unit's `runtime.tar` is recommended.** `install.sh` also runs an on-unit dynamic linker pre-check before touching `/` and aborts cleanly if any symbol is missing.

**Prerequisites**: ENET cable connected to the vehicle OBD port with head-unit SSH enabled (`169.254.1.0`).

```sh
# 1. Copy the downloaded package to /tmp on the head unit
scp GaugeApp-JCW-v1.0.3-EntryNav2-1280x480.tar root@169.254.1.0:/tmp/

# 2. SSH into the head unit and install
ssh root@169.254.1.0
cd /tmp && tar -xf GaugeApp-JCW-v1.0.3-EntryNav2-1280x480.tar
cd /tmp/GaugeApp && sh install.sh

# 3. Verify '/' is back to 'ro' before rebooting
grep ' / ' /proc/mounts
reboot
```

- **Disable without uninstalling**: `touch /var/local/data/GaugeApp/app.disable && reboot`.
- **Uninstall**: run `sh /tmp/GaugeApp/uninstall.sh`, verify `/` is `ro`, then `reboot`.
- **Diagnostics**: `/var/local/data/GaugeApp/gauge-app.log`.

---

### Option B: Build from Source (Recommended for Different Firmware Versions)

#### Host Unit Tests
```bash
make -C tests check
python3 tests/jcw_resource_test.py
```

#### Offline EntryNav2 Cross-Build & ELF Verification
Requires Python 3.9+, [Zig](https://ziglang.org/) (tested `0.17.1`), `llvm-ifs`, `llvm-readelf`, and your own head unit's `runtime.tar`:
```bash
python3 toolchain/jcw_arm.py build  --runtime /path/to/runtime.tar
python3 toolchain/jcw_arm.py verify --runtime /path/to/runtime.tar
python3 tests/accept_jcw_artifact.py dist/EntryNav2/JCW-1280x480/GaugeApp.tar
```
The output package is `dist/EntryNav2/JCW-1280x480/GaugeApp.tar` (install with the same commands as Option A; see [docs/JCW_EntryNav2_build.md](docs/JCW_EntryNav2_build.md) for full details).

---

## 5. Credits & License

- **Upstream & Font Credits**: [MGD4096/Gauge-App-for-NBTEvo-and-EntryNav2](https://github.com/MGD4096/Gauge-App-for-NBTEvo-and-EntryNav2) and [Noto Sans SC](https://github.com/notofonts/noto-cjk) (SIL OFL 1.1).
- **License**: **[PolyForm Noncommercial License 1.0.0](https://polyformproject.org/licenses/noncommercial/1.0.0/)** — personal, educational, and noncommercial use only. **Commercial use is strictly prohibited.**

> **If you like this project, please drop a Star ⭐!**

### Optional boost display on EntryNav2

To opt in, put the verified diagnostic gateway IPv4 address (169.254.x.x) alone in /var/local/data/GaugeApp/boost-gateway.txt and restart the plugin. Remove the file and restart to disable. The gateway address is separate from the head unit's SSH address. Leave this feature off during other diagnostic sessions.

While Home is visible, a background worker reads DME pressure via HSFZ on TCP 6801 using UDS ReadDataByIdentifier. It subtracts ambient pressure (4201, raw / 256 kPa) from actual (4205, raw / 128 kPa) and target (4AB0, raw / 256 kPa). Values are in relative bar. The bar fills at 2.5 bar. Peak tracks positive samples observed on Home since plugin startup. Live values expire after 800 ms. An unsupported target is skipped until restart.

Experimental. Validate identifiers and scaling against a trusted logger for your DME. The socket tests use synthetic data. References include [BoostDeck signals](https://github.com/CallMeLewis/EntryNav-Apps/blob/main/docs/SIGNALS.md) and [Countryman measurements](https://pelican.clutch.engineering/cars/mini/countryman/parameters).
