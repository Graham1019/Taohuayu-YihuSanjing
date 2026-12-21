"""West Lake integration itinerary, normalized 16:9 visitor input only."""
from pathlib import Path

ORIGIN = (.375, .500)
GROVE = (.281, .522)
POT = (.547056, .516890)
TEA = (.569364, .694898)
TRIPS = 5


class Track:
    def __init__(self):
        self.t = 0.
        self.events, self.marks = [], {}
        self.transitions = []
        self.photos = []

    def cue(self, action, a=0, b=0):
        self.events.append((self.t, action, a, b))

    def wait(self, seconds):
        self.t += seconds

    def key(self, code, gap=.18):
        key = ord(code) if isinstance(code, str) else code
        self.cue("key", key, 1)
        self.wait(.045)
        self.cue("key", key, 0)
        self.wait(gap - .045)

    def click(self, pos, after=.14):
        self.cue("move", *pos)
        self.wait(.062)
        self.cue("button", 0, 1)
        self.wait(.076)
        self.cue("button", 0, 0)
        self.wait(after)

    def panel(self, x, y):
        self.click((x / 1600, y / 900))

    def pause_in_gust(self):
        # Freeze a non-zero hand wind before lifting the button.
        self.cue("move", .58, .41)
        self.wait(.05)
        self.cue("button", 1, 1)
        for _ in range(60):
            self.wait(1 / 100)
            self.cue("gust", .0062, -.003)
        self.key(32, .12)
        self.cue("button", 1, 0)
        self.wait(.16)

    def adjust_lens(self):
        self.cue("move", .50, .51)
        self.wait(.07)
        self.cue("button", 0, 1)
        for i in range(1, 31):
            self.wait(.012)
            self.cue("move", .50 + .0034 * i, .51 - .0011 * i)
        self.wait(.06)
        self.cue("button", 0, 0)
        self.wait(.07)
        self.cue("wheel", 2)
        self.wait(.21)

    def cross(self, pos, dest):
        self.click(pos, .075)
        self.transitions.append(dest)
        self.cue("await", len(self.transitions))
        self.wait(.17)

    def mark(self, n, label, photo=False):
        self.marks[str(n)] = label
        self.cue("mark", n)
        if photo:
            self.photos.append(n)
            self.key("X", .35)
        else:
            self.wait(.20)

    def text(self):
        lines = ["# elapsed_s action x/code y/pressed. await waits for a settled portal."]
        for t, op, x, y in self.events:
            lines.append(f"{t:.6f} {op} {x:.8f} {y:.8f}")
        return "\n".join(lines) + "\n"

    def write(self, filename):
        Path(filename).write_text(self.text(), encoding="ascii")


def itinerary():
    a = Track()
    a.cue("await")
    a.wait(.16)
    a.key(295)  # Give the island an independent pending spring.
    a.key("B")
    a.key(32)
    a.mark(101, "桃花屿待开花")
    a.cross(ORIGIN, "grove")
    a.mark(102, "桃花林")
    a.cross(GROVE, "islet")
    a.mark(103, "返回桃花屿")
    # Y starts the background lake build. Click in its first rendered frames.
    a.key("Y", .070)
    a.mark(104, "初访前的茶壶")
    a.cross(POT, "westlake")
    a.mark(105, "初访茶席", True)
    a.panel(125, 54)    # open from the actual lake UI
    a.panel(339, 113)   # 曲院风荷
    a.panel(244, 426)   # rain
    a.panel(325, 469)   # night
    a.panel(407, 511)   # winter
    a.mark(106, "点选雨、夜与冬，仍暂停")
    a.panel(313, 706)   # resume from the UI
    a.wait(3.65)
    a.mark(107, "冬夜雨景", True)
    a.panel(405, 424)   # snow
    a.panel(405, 469)   # dawn
    a.wait(.55)
    a.mark(108, "雨雪和夜晨交替", True)
    a.panel(105, 661)   # small boat, closes menu
    a.wait(2.22)
    a.pause_in_gust()
    a.mark(1081, "带风暂停，尚未转镜", True)
    a.adjust_lens()
    a.mark(109, "暂停后在船上左拖和滚轮", True)
    a.key(292, .35)
    a.mark(110, "从船进入 F3 林场")
    a.key("1", .35)
    a.mark(111, "从林场返回雪舟", True)
    for j in range(TRIPS):
        a.key("Z", .19)
        a.cross((345 / 1600, 819 / 900), "islet")
        if j == 0:
            a.mark(112, "离湖后的桃花屿")
        a.cross(POT, "westlake")
        if j == 0:
            a.mark(113, "重新入湖仍在舟上", True)
        elif j == TRIPS - 1:
            a.mark(114, "多次往返后仍在舟上", True)
        else:
            a.wait(.36)
    a.key(32)
    a.wait(1.55)
    a.mark(115, "恢复行舟与时钟", True)
    a.key("G", .55)
    a.mark(1151, "就近上岸步行", True)
    a.key(32)
    a.key(268, .30)
    a.mark(116, "回到湖中茶席", True)
    a.cross(TEA, "islet")
    a.mark(117, "点壶返回桃花屿")
    a.key(256)
    return a
