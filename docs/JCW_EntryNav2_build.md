# F56 JCW / EntryNav2 — offline build (1280×480 only)

Use this target, **not** `make db`, `make entrynav2-dist`, or the legacy Windows packer: their resource directories describe the original multi-page gauge. This target generates a fresh resource set in a temporary directory. It does not modify `plugin/`, install anything, or contact a vehicle.

From the project root, with your own authorized EntryNav2 runtime backup:

```sh
python3 tests/jcw_resource_test.py
python3 toolchain/jcw_arm.py build --runtime /path/to/runtime.tar
python3 toolchain/jcw_arm.py verify --runtime /path/to/runtime.tar
python3 tests/accept_jcw_artifact.py dist/EntryNav2/JCW-1280x480/GaugeApp.tar
```

The output is `dist/EntryNav2/JCW-1280x480/GaugeApp.tar`. Use `--package PATH` to build or verify another filename. To review only the fresh XML, image DB, text DB and manifest: `python3 toolchain/jcw_resources.py build/jcw-resources`. No Pillow or font download is needed; the renderer uses the committed glyph atlas. The tar contains the font license. The six upstream frame packs remain in `plugin/` but are excluded from this target: `render.cpp` draws and encodes pixels in memory, and `frames.cpp` passes the resulting bytes to `bmw::Image`, without loading pack files.

**Toolchain.** Python 3.9+, Zig (tested 0.17.1), LLVM `llvm-ifs` and `llvm-readelf` (or GNU `readelf`), and zlib development headers `zlib.h`, `zconf.h`. Set `ZIG`, `LLVM_IFS`, `READELF` or `ZLIB_INCLUDE` to override discovery. The build copies only the two zlib headers from the selected directory; it does not use the host SDK as a target sysroot. The target `libz.so.1` comes from the backup. `zig c++` supplies `<new>` and compiles PIC C++98 objects for `arm-linux-gnueabihf.2.15`, Cortex-A15/NEON. The separate `zig cc` link uses target libstdc++, not host C++ or Zig libc++; `-lc` enables Zig’s target glibc compatibility objects (notably old ARM `stat` via `__xstat`).

`toolchain/jcw_arm.py:OEM` lists the exact regular archive members used, including `/opt/hmi/lib/{libAppFramework.A.so,libCoreFramework.A.so}`, eglibc 2.15, libstdc++ 6.0.17 and zlib 1.2.8. Different firmware is not silently substituted. The old framework dynamic symbol tables contain misplaced local end-of-section symbols rejected by LLD. `llvm-ifs` generates temporary link-only interfaces from those two originals. The verification compares the linked plugin’s versioned strong dynamic imports to exports of the **untouched** originals and the actual target runtime libraries, checks the `Runnable` vtable looked up dynamically and the exported `pluginAppInfo`. No OEM library or interface goes in the package.

**What verify means.** The verifier reads the final tar directly, rejects missing, extra, duplicate or nonregular entries, checks modes and installer `FILES`, and regenerates both the resources and ELF before comparing member bytes. Use the same source and toolchain for this last check. Fixed archive metadata and build time macros make repeated builds comparable. A passing build is not a dynamic loader test or an authorization to install. The tar carries the upstream normal installer/uninstaller for an already-authorized environment; it does not modify the existing HMI executable or provide access activation.

**Native navigation.** Entry `raAction` `6` opens the remembered page (`hmiAction` `8/11/13/14` → states `10/15/16/17`, render models `99/1099/2099/3099`), preview model `22` → state `10`. The four pages plus `主题风格` (`hmiAction` `19` → state `18`, with strict 1:1 `raAction` `30..33` selecting `JCW 圆环` / `BMW M4 GT4` / `F1 PCU-8D` / `WRC Rally1`) appear in the root `optionComponents` inherited by child states. Every RHMI XML ID (excluding `<property>`) is verified globally unique. Each page requests one visible 1280×480 image at `(0,0)`.

**Still unverified on this F56.** Parked acceptance must establish plugin discovery and loader/lifecycle compatibility; visibility of the native entry, preview and OPTION choices; correct live model updates on enter, return and page switches; and actual drawable bounds, scaling, cropping and update cadence. Upstream [F40 diagnostics](../README.md) report approximately **1250×470** of visible app area on a 1280×480 panel, for a different layout. A 1280×480 PNG and matching XML are not evidence that the F56 grants physical full-screen access; tiling inside the same container cannot by itself expand its viewport.
