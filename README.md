# MINI EntryNav2 JCW 全景运动仪表原生插件（`MINI-EntryNav2-JCW-Gauge`）

**语言 / Language：** [简体中文](README.md) | [English](README.en.md)

> **如果这个项目对你有帮助或启发，欢迎点击右上角点个 Star ⭐ 支持一下！**
>
> **姊妹项目**：如果你同时想要把 iPhone CarPlay 导航投射到原厂光学风挡抬头显示，欢迎查看 **[MINI EntryNav2 CarPlay → 原厂光学 MOST HUD](https://github.com/cerary/mini-entrynav2-carplay-hud)** —— 两套插件均已在 2021 MINI F56 JCW 上长期联调共存稳定运行。
>
> **开源协议与上游致谢**：本项目基于 [MGD4096/Gauge-App-for-NBTEvo-and-EntryNav2](https://github.com/MGD4096/Gauge-App-for-NBTEvo-and-EntryNav2) 的 BMW RHMI `PluginApp` 框架接口二次开发，**全面重构了同心圆原生软渲染仪表界面、四页信息架构、F56 JCW 真车总线标定、低负载后台休眠调度及 Zig 离线编译链**；延续原项目 **[PolyForm Noncommercial License 1.0.0](https://polyformproject.org/licenses/noncommercial/1.0.0/)**（仅限个人学习与非商业自用，**严禁任何商业用途**），中文字形图集遵循 SIL Open Font License 1.1（见 [res/jcw-native/OFL.txt](res/jcw-native/OFL.txt)）。

专为 **MINI F56 JCW（EntryNav2 1280×480 中控圆屏）** 深度重构打造的原生车机运动仪表插件（`libGaugeApp.so`）。直接运行于车机 `HmiMain3D` 原生 RHMI 框架内，通过宝马原厂 **CDS（Car Data Service）** 总线直读 **26+ 项车辆实时数据**：**零外接硬件、免插 OBD 盒子、独立原生运行不占用 CarPlay**。

> **🚗 车型适配与前置条件（请先阅读）**：
> - 本项目的同心圆几何布局、圆心偏移（`centerX = 542`）、制动融合标定、B48 油耗系数、方向盘转角符号与四页全中文界面，**均基于 2021 款 MINI F56 JCW（EntryNav2 ARMv7 Linux 3.12.25，固件 `202005181837`，1280×480 屏幕）实车开发、校准与长期验证**。
> - 本项目所有运行库提取、交叉链接与车机部署操作，**均以“你的 EntryNav2 主机已通过 ENET 开通 `root` SSH 登录权限”为绝对前提**；**出于主机厂版权与合规原因，本仓库不提供任何解锁/开通车机 SSH `root` 权限的方法、工具或密钥**。
> - 本仓库仅包含纯源码、自建字形图集、离线构建脚本与主机单元测试，**不包含车机闭源运行库与 Android 调试 APK**。

---

## 一、四套内置主题全景海报与实车效果

### 1. 四套主题全景海报（`JCW-1.1.0`，OPTION → 主题风格一键切换 · 全部为真实 C++ 引擎 `1280×480` 实渲原图）

| 默认主题 · JCW 圆环（7 弧 3D 同心圆） | 主题 01 · BMW M4 GT4（Bosch DDU 赛用矩阵） |
| :---: | :---: |
| ![JCW 圆环主题海报](docs/images/theme-00-jcw-ring.png) | ![BMW M4 GT4 主题海报](docs/images/theme-01-bmw-m4-gt4.png) |

| 主题 02 · F1 PCU-8D（方程式纯白顶格网） | 主题 03 · WRC Rally1（拉力赛段 STAGE MODE） |
| :---: | :---: |
| ![F1 PCU-8D 主题海报](docs/images/theme-02-f1-pcu-8d.png) | ![WRC Rally1 主题海报](docs/images/theme-03-wrc-rally1.png) |

### 2. 实车夜拍（JCW 同心圆与 MINI 中控红色 LED 灯环视觉融合）

| 01 · 运动仪表（`JCW Gauge`） | 02 · 油耗与行程（`Fuel / Trip`） |
| :---: | :---: |
| ![01 运动仪表实拍](docs/images/realcar-01-sport.jpg) | ![02 油耗与行程实拍](docs/images/realcar-02-fuel-trip.jpg) |

| 03 · 性能计时（`Performance`） | 04 · 车辆状态（`Vehicle Status`） |
| :---: | :---: |
| ![03 性能计时实拍](docs/images/realcar-03-performance.jpg) | ![04 车辆状态实拍](docs/images/realcar-04-vehicle.jpg) |

---

## 二、核心特点（相比上游原版的全面重构与真车标定）

### 1. 四套内置独立主题 + 3D 同心圆与专业赛车软渲染引擎（`JCW-1.1.0`）
- **四套风格一键切换（OPTION → 主题风格，持久化记忆）**：
  - **JCW 圆环（默认）**：围绕 MINI F56 中控屏物理圆心（`centerX = 542`）对称排布的 **7 弧 3D 同心圆**（左 3 弧：油门/制动、发动机转速 `0–7000 rpm`、挡位；中央：黑曜石 G-FORCE 点阵表；右 4 弧：机油、冷却液、扭矩、功率），3D 金属表圈 + 暗色透底磨砂，天然适配 ID5 深黑与 ID6 灰蓝/黑底主题。
  - **BMW M4 GT4（Bosch DDU）**：高对比工业数据矩阵 + 顶部 14 颗紧凑换挡 LED + 左右 4+4 固定丝印状态灯柱 + 超温全宽红色告警横幅。
  - **F1 PCU-8D**：纯黑 1px 纯白共享顶格网 + 顶部 15 颗 5-5-5 换挡灯 + 3+3 耳翼警告灯 + 左右全高 `THR`/`BRK` 双竖柱。
  - **WRC Rally1**：`STAGE / ROAD` 赛段标 + 12 块粗犷矩形换挡块 + 3px 粗白硬核线条 + `184px` 绿→红变色巨字挡位。
- **全开源内置字形图集**：[res/jcw-native/atlas.inc](res/jcw-native/atlas.inc) 与 [res/jcw-native/race_atlas.inc](res/jcw-native/race_atlas.inc) 100% 由官方 SIL OFL 1.1 **Noto Sans SC** 与 **Barlow Condensed Bold** 预光栅化为等宽 4-bit 覆盖率字形图集并编译进 `.so`，**不依赖车机系统字体，无中文乱码或缺字**。

### 2. 按 2021 MINI F56 JCW（B48）真车总线逐项重新校准
实车采集 22 路 CDS 原始数据后，针对原厂数据特性逐项做了工程标定：
- **制动弧条动态融合标定**（[src/render.cpp](src/render.cpp)）：实车发现 EntryNav2 F56 的 `driving.brakeContact` 属于粗粒度开关接触值（轻点刹车即跳 `16 / 20 / 23`），直接线性显示会一碰刹车就拉满；现改为**静止态按阈值归一化 + 行驶态融合真实纵向减速度（`0.08g ~ 0.85g`）平滑映射**，轻踩微亮、重刹线性拉满并记录本次制动峰值。
- **方向盘转角真车符号校准**（[src/jcw_draw.cpp](src/jcw_draw.cpp)）：宝马 CDS `driving.steeringWheel.angle` 采用左打为正、右打为负，画布旋转为顺时针为正；已标定 `kSteerSign = -1.0`，使三辐方向盘动画、12 点钟红标、外圈蓝色转角弧与 `← 左打 / 回正 / 右打 →` 文字与真车方向盘 100% 同步。
- **冷启动机油温度占位过滤**（[src/cds_values.hpp](src/cds_values.hpp)）：EntryNav2 熄火或刚启动传感器未读数时会下发 `{"engine":68,"oil":0}` 占位值，自动结合冷却液温差识别并过滤为未就绪（`—`），彻底避免误报 `0°C`。
- **喷油脉冲油耗即开即显 + 油箱液位精校**（[src/drive_stats.hpp](src/drive_stats.hpp)）：针对 B48 发动机配置默认喷油计数系数 `1.0 μL/step`，首次安装上车即实时显示瞬时油耗、本次均耗与已耗燃油；后台持续累计油箱液位变化（≥ 8 L 后自动完成自校准并持久化至 `fuel-cal.txt`）。
- **纵向 G 值缺失自动微分补算**：当 `driving.acceleration.longitudinal` 返回原厂无效哨兵值 `65535.00` 时，自动由 `driving.speedActual` 微分平滑推算纵向加速度，保证 G 值圆盘四向完整且刹车融合始终可用。

### 3. 面向车机长期稳定的零常驻低负载架构（`JCW-1.1.0`）
由于 `libGaugeApp.so` 直接运行在 `HmiMain3D` 进程内部（双核 Cortex-A15 平台），`JCW-1.1.0` 做了系统级性能与内存瘦身：
- **彻底杜绝后台偷画 + 后台 0 KB 渲染内存常驻**：独立解析 `hmi.graphicalContext` 的 `menuTitle` 与 `appType`（兼容字符串与数字）；一旦切到 CarPlay、倒车影像、原厂菜单、`选项` 或 `MINI 互联应用`，立刻切入 `kVisOther` **零绘图、零压缩、零 Etch 图片推送**，定时器退避至 **`1000 ms`（1 Hz）**，并**立即释放全部按需分配的 RGBA/PNG/zlib/3D 静态缓冲（约 `7.6 MB -> 0 KB`）**。
- **前台 `5 FPS`（`200 ms`）+ 显示精度量化去重 + 静态 3D 底图缓存**：前台帧率对齐原车 CDS 刷新节拍；按界面显示精度量化过滤抖动（赛车主题次级页外壳 LED 亦按真实阈值离散化）；`JCW 圆环` 3D 底图整帧缓存，三大赛车主题单帧 PNG 仅 `53–75 KB`（算力开销仅为圆环模式的 1/4）。
- **持久化复用 `zlib` 压缩流 + 防重入与并发加固**：[src/jcw_png.hpp](src/jcw_png.hpp) 复用单个 `z_stream` 消除每帧堆抖动；`monoMs()` 采用 `pthread_once` 启动原点偏移防 32 位 24.85 天溢出；`StandInRunnable` 绑定不可变代际令牌杜绝重入双循环。
- **开机错峰渲染 + 去周期 `fsync()` 阻塞**：`onInit()` 首帧画完入口预览后立即释放缓冲，次页 `1..3` 错峰/按需渲染；周期统计落盘间隔 `300 s` 且取消周期 `fsync()`（`settings.txt`、`app-guard` 与退出 `onFinalize` 保留完整原子写校验与 `fsync()`）。
- **双重防变砖安全机制**：内置 `app-guard`（120 秒内连续异常重启 3 次自动熔断停用）与免卸载熔断开关（存在 `/var/local/data/GaugeApp/app.disable` 即开机静默退出）。

### 4. 现代化离线可复现交叉构建链（Zig + `llvm-ifs`）
- 无需配置老旧 Ubuntu 12.04 Docker 环境，直接通过 [toolchain/jcw_arm.py](toolchain/jcw_arm.py) 配合 Zig (`arm-linux-gnueabihf.2.15`, `cortex_a15+neon`) 与 `llvm-ifs` 对照原车 `runtime.tar` 编译打包，并对最终 `.so` 逐一验证全部 **72 项强符号导入**（含 12 个 BMW Framework 符号与 `Runnable` vtable）与 RHMI XML 全局 ID 唯一性。

---

## 三、四大页面与主题切换详解

安装后入口位于中控 **「MINI 互联应用 → JCW Gauge」**，支持 iDrive 旋钮与触控操作；在任意页面按实体 **`OPTION`** 键即可在 **4 个功能页面** 间切换，或进入 **「主题风格」** 子菜单（`hmiState 18`）在 **JCW 圆环 / BMW M4 GT4 / F1 PCU-8D / WRC Rally1** 四套主题间一键切换并持久化记忆：

### 01 · 运动仪表（`JCW Gauge` / 主页）
| 区域（以默认 JCW 圆环 7 弧为例） | 显示项 | 标定与交互细节 |
|---|---|---|
| 左侧弧环 | **油门开度（%）/ 制动强度** | 实时开度弧条 + 峰值金标；制动经开关量与纵向减速度融合标定，脚感线性真实 |
| 左侧弧环 | **发动机转速（`0–7000 rpm`）** | 实时转速弧条、`6500 rpm` 红线警告区与本行程最高转速金标；三套赛车主题同步提供顶部换挡 LED 提示条 |
| 左侧弧环 | **挡位与换挡提示** | 实时显示 `P / R / N / D1–D8` 及原车升/降挡建议箭头 |
| 中央圆盘 | **实时 G-FORCE 二维表** | 实时横向/纵向 G 点、运动轨迹残影拖尾、上/下/左/右四向最大 G 值记录（刹车/加速/左弯/右弯） |
| 右侧弧环 | **机油温度（°C）**、**冷却液温度（°C）** | 按冷车蓝 / 正常绿 / 高温橙红平滑变色；自动过滤冷车 `oil=0` 占位；带本行程最高温金色峰值刻度 |
| 右侧弧环 | **发动机扭矩（N·m）**、**发动机功率（kW）** | `0–360 N·m` 实时扭矩、`0–170 kW` 实时功率（由 `torque × rpm` 计算），均带本行程金色峰值刻度 |

### 02 · 油耗与行程（`油耗与行程`）
| 区域 | 显示项 | 标定与交互细节 |
|---|---|---|
| 左侧弧环 | **剩余油量（L）**、**预计续航（km）** | 实时油箱液位与续航里程，低油量平滑渐变提醒 |
| 中央圆盘 | **瞬时油耗** + **近 5 分钟趋势柱图** | 行驶（≥ 3 km/h）自动显示 `L/100km`，怠速自动切换 `L/h`；下方 30 段动态柱图展示近 5 分钟油耗走势 |
| 右侧弧环 | **本次平均油耗**、**本次已耗燃油（L）** | 本次启动以来的行程均耗与累计耗油量；默认即显并随加油/消耗满 8 L 自动校准喷油系数 |
| 底部页脚 | **本次里程（km）· 行驶时长（HH:MM）** | 实时累计本次行程里程与用时 |

### 03 · 性能计时（`性能计时`）
| 区域 | 显示项 | 标定与交互细节 |
|---|---|---|
| 中央圆盘 | **`0–100 km/h` 加速计时** | 静止起步自动触发实时读秒与进度光环；完赛自动锁存本次成绩与历史最佳（附 F56 JCW 原厂 6.1s 参考） |
| 左侧弧环 | **`60–100 km/h`**、**`80–120 km/h`** | 行驶中全油门中段再加速与高速超车加速自动触发计时（s） |
| 右侧弧环 | **`100–0 km/h` 制动距离**、**`1/4 英里` 加速** | 自动捕捉百公里全力制动距离（m）与 400 米直线加速用时（s） |

### 04 · 车辆状态（`车辆状态`）
| 区域 | 显示项 | 标定与交互细节 |
|---|---|---|
| 中央圆盘 | **方向盘转角实时模拟盘** + **发动机状态** | 三辐方向盘与 12 点钟红标随真车同步旋转 + 外圈蓝色进度弧 + 精确度数 + `← 左打 / 回正 / 右打 →`；下方显示发动机「运行中 / 启动中 / 已熄火」 |
| 左侧弧环 | **车外温度（°C）**、**车内温度（°C）** | `0.1°C` 精度显示，随温度自动呈现冷暖色弧环 |
| 右侧弧环 | **空调蒸发箱温度（°C）**、**12V 电瓶电量（%）** | 实时监控空调制冷蒸发箱温度与蓄电池健康电量（低电量自动变色预警） |
| 底部页脚 | **原车行车电脑均耗 · 均速** | 直接读取原车 BC 长期平均油耗（`L/100km`）与平均车速（`km/h`） |

---

## 四、已验证平台规格

| 项目 | 实车验证规格 |
|---|---|
| **车辆** | 2021 MINI F56 JCW（B48 发动机，EntryNav2 1280×480 中控屏） |
| **主机平台** | **EntryNav2**（`xse-j6-apn-entryevo`，TI Jacinto 6 ARMv7 Cortex-A15 + NEON，hard-float） |
| **系统与固件** | `Linux 3.12.25-FR21.0` / 固件 `202005181837` / `eglibc 2.15` |
| **运行机制** | `HmiMain3D` 原生 RHMI `PluginApp`（`/opt/hmi/data/ro/Plugins/GaugeApp`，Etch Connector `id=211`） |
| **数据与日志目录** | `/var/local/data/GaugeApp/`（`gauge-app.log`、`max.txt`、`settings.txt`、`fuel-cal.txt`、`torque-env.txt`、`app-guard`） |

---

## 五、安装与构建（普通用户免编译直刷 / 开发者自行编译）

> **⚠️ 安全铁律**：安装插件需要临时将根分区 `/` 挂载为可写（`rw`），**写完并校验后必须立即确认已恢复只读（`ro`），绝对不要在 `/` 处于 `rw` 状态时熄火断电！**

### 方式 A：普通用户免编译直刷（无需配置编译环境）

如果你只需要在同平台车机上直接使用，无需安装 Zig 或配置编译链，可直接到 **[Releases 页面](https://github.com/cerary/MINI-EntryNav2-JCW-Gauge/releases/latest)** 下载最新直刷包（内置 `install.sh` / `uninstall.sh` 与动态库校验，不含任何原厂闭源库）：

> **⚠️ 版本兼容性提示**：Release 内的免编译直刷包基于 **2021 MINI F56 JCW（EntryNav2 1280×480 / 固件 `202005181837` / `eglibc 2.15`）** 编译并实车验证。**如果你的车机版本、固件或屏幕分辨率不同，建议优先采用下方「方式 B：从源码自行编译」的方式**（使用本车 `runtime.tar` 链接并做强符号校验）。`install.sh` 在写入根分区前也会自动调用车机动态链接器预检，若检测到缺少符号会自动中止且不改动系统。

**前置条件**：电脑通过 ENET 线连接车机 OBD 口，且车机已开启 SSH（默认 IP `169.254.1.0`）。

```sh
# 1. 在电脑终端将下载好的直刷包传到车机 /tmp（文件名以 Releases 最新版为准）
scp GaugeApp.tar root@169.254.1.0:/tmp/

# 2. SSH 登录车机并解压安装（install.sh 会自动校验包完整度、预检动态库并写入 /opt/hmi/data/ro/Plugins/GaugeApp）
ssh root@169.254.1.0
cd /tmp && tar -xf GaugeApp.tar
cd /tmp/GaugeApp && sh install.sh

# 3. 务必确认根分区已恢复只读（ro）后再重启车机生效
grep ' / ' /proc/mounts
reboot
```

重启后进入车机 **MINI 互联应用 → JCW Gauge** 即可使用（按旋钮 `OPTION` 键切换 4 个页面或进入「主题风格」切换 4 套主题）。

- **免卸载临时停用**：`touch /var/local/data/GaugeApp/app.disable && reboot`（完全不触碰只读根分区）。
- **一键卸载恢复原厂**：进入 `/tmp/GaugeApp` 运行 `sh uninstall.sh`，确认 `/` 回到 `ro` 后 `reboot`。
- **实车诊断日志**：查看 `/var/local/data/GaugeApp/gauge-app.log` 可确认加载版本、22 路 CDS 首包、主题切换与每一次切屏停绘记录。

---

### 方式 B：开发者从源码自行编译（不同车机固件版本推荐）

#### 1. 主机单元测试（无需交叉工具链）

```bash
make -C tests check
python3 tests/jcw_resource_test.py
```

覆盖范围：CDS 报文解析与边界值、刹车融合/油耗校准/四页快照量化（`test_jcw_snapshot`）、RHMI XML 全局 ID 唯一性断言、完整 PluginApp 生命周期（开机首帧、后台防偷画、`200ms/1000ms` 动态切档、退后台 0 KB 缓冲释放、4 主题切换与跨重启持久化、未清队列重入防双循环、`app-guard` 3 次熔断）以及安装包脚本测试。

#### 2. EntryNav2 ARMv7 离线交叉编译与强符号校验

需要本机安装 Python 3.9+、[Zig](https://ziglang.org/)（实测 `0.17.1`）、LLVM `llvm-ifs` / `llvm-readelf`，并准备从你**自己车机**备份出的 `runtime.tar`（含 `/opt/hmi/lib/lib{App,Core}Framework.A.so` 与基础运行库，**切勿提交到公开仓库**）：

```bash
python3 toolchain/jcw_arm.py build  --runtime /path/to/runtime.tar
python3 toolchain/jcw_arm.py verify --runtime /path/to/runtime.tar
python3 tests/accept_jcw_artifact.py dist/EntryNav2/JCW-1280x480/GaugeApp.tar
```

编译产物位于 `dist/EntryNav2/JCW-1280x480/GaugeApp.tar`，安装命令与「方式 A」完全一致（详细构建说明见 [docs/JCW_EntryNav2_build.md](docs/JCW_EntryNav2_build.md)）。

---

## 六、版本记录

| 版本 | 核心更新内容 |
|---|---|
| **`JCW-1.1.0`**（当前最新） | • **四套主题原生切换**：OPTION 菜单新增「主题风格」子页（`hmiState 18`），支持 **JCW 圆环（7 弧 3D 含转速）**、**BMW M4 GT4（Bosch DDU）**、**F1 PCU-8D** 与 **WRC Rally1** 四套独立主题一键切换并持久化记忆。<br>• **全量统一 SIL OFL 1.1 字形图集**：重生成统一字重/基线的 `atlas.inc`（Noto Sans SC）并新增等宽赛车数字图集 `race_atlas.inc`（Noto Sans SC + Barlow Condensed Bold），消除字形大小/基线不一致。<br>• **后台 0 KB 内存瘦身与并发加固**：`rgb/png/zlib/3D` 缓冲改为按需分配并在启动预览后/退后台时全量释放（`~7.6 MB -> 0 KB`），后台轮询降为 `1000 ms (1 Hz)`，U 盘日志目录扫描放宽至 `30 s`；修复 `monoMs()` 32 位溢出与 `pthread_once` 并发保护、每 `Runnable` 绑定不可变代际令牌防重入双循环，并补齐 RHMI XML 全局 ID 唯一性断言与 ASan/UBSan 144 帧极值压测。 |
| **`JCW-1.0.3`** | • 彻底杜绝后台偷画、前台 `200 ms (5 FPS)` 量化去重、持久化 `zlib` 复用、方向盘转角符号校准（`kSteerSign = -1.0`）及 50+ 分钟不插线实车零重启验证。 |
| **`JCW-1.0.2`** | • 完成 MINI F56 JCW 专属 4 页全中文原生 `1280×480` 同心圆软渲染引擎重构、内置 Noto Sans SC 字形图集、F56 刹车融合标定、B48 默认油耗系数直显及 Zig + `llvm-ifs` 离线构建链。 |
| **`v1.0.0 ~ v1.0.2`（上游）** | • 上游 [MGD4096/Gauge-App-for-NBTEvo-and-EntryNav2](https://github.com/MGD4096/Gauge-App-for-NBTEvo-and-EntryNav2) 原版多页切片框架与 NBT Evo / EntryNav2 插件加载基础设施。 |

---

## 七、致谢与非商业开源许可

- **上游与社区致谢**：
  - [MGD4096/Gauge-App-for-NBTEvo-and-EntryNav2](https://github.com/MGD4096/Gauge-App-for-NBTEvo-and-EntryNav2)（原版 RHMI PluginApp 框架、CDS 解析基础与安装脚本）
  - [Noto Sans SC](https://github.com/notofonts/noto-cjk) & [Barlow Condensed](https://github.com/jpt/barlow)（SIL Open Font License 1.1，用于编译期生成 `atlas.inc` / `race_atlas.inc` 字形图集）
- **开源许可协议**：本项目代码遵循 **[PolyForm Noncommercial License 1.0.0](https://polyformproject.org/licenses/noncommercial/1.0.0/)**（见源码头部 SPDX 声明）：
  - ✅ **允许**：个人学习、技术研究、自车非商业使用与非商业二次开发（须保留版权与许可声明）。
  - ❌ **严禁商用**：禁止用于任何收费刷机/安装、商业打包或商业集成用途。

> **喜欢这个项目的话，欢迎点个 Star ⭐ 支持！**
