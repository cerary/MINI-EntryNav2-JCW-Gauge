"""Documented character set & SIL OFL 1.1 specification for res/jcw-native/race_atlas.inc.
Generated from official SIL OFL 1.1 Noto Sans SC (wght=600) + Barlow Condensed Bold
with fixed tabular digit advance locked to '8' for sizes >= 24 px.
"""
CJK_ALL = (
    "与性能辆状态冷却液机油水温转速挡位油门制动扭矩功率车速四向峰值升降低高温作用释放"
    "加速度余油剩余油量均耗本次平均续航预计瞬时油耗里程行驶时长已耗燃油近分钟计时中无数据"
    "上次成绩最佳待测原厂参考非本车英里方向盘转角回正左右打待机电瓶车外内温度空调蒸发箱"
    "发动机运行已熄火启动长期均速开源段超百公之一趋势赛路"
)
ASCII_ALL = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz.:·/-–—°%×()↑↓←→¼+&! "

# (pixel_size, characters, primary_cjk)
SPECS = [
    (11, ASCII_ALL, False),
    (13, ASCII_ALL, False),
    (15, ASCII_ALL + CJK_ALL, True),
    (18, ASCII_ALL + CJK_ALL, True),
    (24, ASCII_ALL + "作用释放↑↓←→升挡降左打右回正运行中已熄火启动待测计时赛段道路", True),
    (32, ASCII_ALL + "作用释放↑↓←→升挡降左打右回正运行中已熄火启动待测计时", True),
    (38, ASCII_ALL + "作用释放待测回正运行中已熄火启动←→左右打", True),
    (44, "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ.:-—%°gLRVskm/ ", False),
    (52, "0123456789.:-—%°gskm/LRV 回正", False),
    (66, "0123456789.:-—%°smV ", False),
    (96, "0123456789.-—", False),
    (104, "0123456789.:-—s", False),
    (152, "0123456789DPRN—", False),
    (184, "0123456789DPRN—", False),
]
