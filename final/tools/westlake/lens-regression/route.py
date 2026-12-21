"""Replay through the visitor input layer. Coordinates refer to the actual card."""
from dataclasses import dataclass
from math import atan, degrees, radians, tan
from pathlib import Path
import re


@dataclass
class Plate:
    name: str
    eye: list
    direction: list
    fov: float
    site: int
    width: int
    height: int
    season: int
    sky: int
    hour: int
    twilight: float
    visibility: float
    clearing: bool

    def preview(self, width, height):
        ratio = self.width * height / (self.height * width)
        return min(170, degrees(2 * atan(max(1, ratio) * tan(radians(self.fov / 2)))))


def plates():
    """Read the declared poses as an independent reference for actual inputs."""
    path = Path(__file__).resolve().parents[3] / "westlake" / "FramePlates.hpp"
    pattern = r'\{\{"(retake-\w+)",\{([^{}]*)\},\{([^{}]*)\},([^{}]+)\},\s*([^{}]+)\}'
    result = []
    for name, start, end, angle, settings in re.findall(pattern, path.read_text(encoding="utf8")):
        eye = [float(x.rstrip("f")) for x in start.split(",")]
        ray = [float(x.rstrip("f")) - y for x, y in zip(end.split(","), eye)]
        forward = [x / sum(c * c for c in ray)**.5 for x in ray]
        f = settings.split(",")
        result.append(Plate(name, eye, forward, float(angle.rstrip("f")), *map(int, f[:6]),
                            float(f[6].rstrip("f")), float(f[7].rstrip("f")), f[8].strip() == "true"))
    expected = "O01 T02 O03 T04 T05 T06 O07 T08 O09 O10 T10 K1A1526 K1A1566 K1A1575 K1A1595 K1A1603 O02 K1A1558"
    if [x.name for x in result] != ["retake-" + i for i in expected.split()]:
        raise ValueError("取景卡片名称、排列或数据格式已改变")
    return result


class Replay:
    def __init__(self, width, height, options):
        self.width, self.height = width, height
        self.options = options
        self.time = 0.
        self.cues = []
        self.photos = []
        self.cue("await", delay=.09)

    def cue(self, event, x=0, y=0, delay=.025):
        self.cues.append(f"{self.time:.5f} {event} {x:.10f} {y:.10f}")
        self.time += delay

    def barrier(self):
        # Stop the script clock until the frame has been presented.
        self.cue("await")

    def key(self, code, delay=.04):
        key = ord(code) if isinstance(code, str) else code
        self.cue("key", key, 1)
        self.cue("key", key, 0, delay)

    def point(self, x, y):
        self.cue("move", x / self.width, y / self.height)

    def click(self, x, y):
        self.point(x, y)
        self.cue("button", 0, 1)
        self.cue("button", 0, 0, .04)

    def choose(self, i):
        self.click(146 + (i % 2) * 202, 138 + 35 * (i // 2) if i < 10 else 343 + 35 * ((i - 10) // 2))
        self.barrier()

    def photo(self, label, original=False, button=False):
        self.photos.append(label)
        if button:
            self.click(157 if original else 379, 797)
        else:
            self.key(257 if original else "X")
        self.barrier()

    def mark(self, n):
        self.cue("mark", n)
        self.barrier()

    def script(self):
        return "\n".join(self.cues) + "\n"


def interface():
    # The 16:9 layout in the renderer corresponds to 1600 by 900 logical units.
    r = Replay(1600, 900, ["--lake", "tea", "--season", "0", "--weather", "1", "--hour", "3"])
    r.key(32)
    r.key("Z")
    r.mark(1)
    r.click(394, 558)
    r.mark(2)
    for i, plate in enumerate(plates()):
        # Freeze the world. Travel must leave every atmospheric target alone.
        r.choose(i)
        r.photo("pre-" + plate.name, button=i == 0)
        r.mark(10 + i)
        r.click(245, 538)  # apply the selected atmosphere separately
        r.photo(plate.name, True, button=i == 0)
    r.key(259)  # backspace to the original Z page
    r.mark(31)
    r.key("Z")
    r.key(290)
    r.cue("mark", 32)
    return r


def upright():
    # One odd window checks Retina alignment plus expansion of the vertical
    # lens to show the full width of a landscape photograph.
    r = Replay(763, 1151, ["--lake", "retake-O07", "--intent"])
    r.key(32)
    r.photo("tall-direct")
    r.key("P")
    r.mark(41)
    r.photo("tall-preview")
    r.photo("tall-negative", True)
    r.key("P")
    r.mark(42)
    r.key("H")
    r.mark(43)
    r.key("H")
    r.key("P")
    # At this aspect 1280 logical units across, 1.44× card scale.
    r.click(146 * 1.44 * r.width / 1280, 183 * 1.44 * r.width / 1280)
    r.mark(44)
    r.photo("tall-switch", True)
    return r


def gestures():
    r = Replay(1600, 900, ["--lake", "retake-T06", "--intent"])
    r.key("P")
    r.mark(50)
    # Keep the pointer over the plate, move across the card margin, release
    # over the pond. The slider retains pointer ownership throughout.
    r.point(68, 623)
    r.cue("button", 0, 1)
    for x in (158, 248, 338, 428, 1030):
        r.point(x, 623)
    r.cue("button", 0, 0)
    r.mark(51)
    r.photo("after-drag")
    r.click(248, 623)
    r.click(247, 746)  # snow clearing independent of the pinned light
    r.photo("snow-pin")
    r.click(247, 746)
    r.photo("snow-fall")
    # No stale plate click on returning from clean mode.
    r.point(143, 146)
    r.cue("button", 0, 1)
    r.key("H")
    r.key("H")
    r.cue("button", 0, 0)
    # Start a drag on a different station, then return before releasing.
    r.point(353, 144)
    r.cue("button", 0, 1)
    r.point(1253, 334)
    r.point(353, 144)
    r.cue("button", 0, 0)
    # A click on the matte cannot touch the water.
    r.click(725, 637)
    r.mark(52)
    r.key(32)
    r.photo("inset")
    r.click(110, 746)  # hide the gate
    r.mark(53)
    r.photo("guide-off")
    r.click(110, 746)
    r.key(32)
    r.mark(54)
    # Pixel (1070,668) in the inset maps to the original pond at (849,737).
    # Both resolved hits must be in the same small patch of water.
    r.click(1070.5, 668.5)
    r.key("P")
    r.barrier()
    r.click(849.5, 737.5)
    r.mark(55)
    r.photo("pond", True)
    r.key("C")
    r.key("K")
    r.mark(56)
    r.photo("eco", True)
    # Enter and F3 in the same batch. The accepted photograph belongs to
    # the lake, and the separate performance world must remain available.
    r.photos.append("before-range")
    for key in (257, 292):
        r.cue("key", key, 1, 0)
        r.cue("key", key, 0, 0)
    r.barrier()
    r.time += .46
    r.mark(57)
    r.key("1")
    r.barrier()
    r.mark(58)
    r.photo("after-range", True)
    return r


def guide():
    r = Replay(1600, 900, ["--lake", "retake-T04", "--intent"])
    r.photo("winter-start", True)
    r.key("P")
    r.click(333, 58)  # hide bridge visitors
    r.mark(60)
    r.key(259)
    r.click(100, 706)  # the original guide button
    r.time += .28
    r.mark(61)
    r.key(293)  # F4 takes over
    r.mark(62)
    r.key("P")
    r.choose(6)
    r.key(259)
    r.click(219, 706)  # glide the retake lens
    r.time += .35
    r.mark(63)
    r.key(298)
    r.mark(64)
    r.key("U")
    r.cue("mark", 65, delay=.17)  # chart and help deliberately suspend camera picking
    r.key(259)
    r.mark(66)
    r.key("P")
    r.mark(67)
    r.key(291)
    r.mark(68)
    r.key(291)
    r.key(290)
    r.cue("mark", 69, delay=.17)
    r.key(290)
    r.key("P")
    r.key("Y")
    r.mark(70)
    r.key(268)
    r.key("Z")
    r.click(350, 819)
    r.cue("await", 1)
    r.mark(71)
    r.key("P")  # original island pigment control
    r.mark(72)
    r.photo("islet-pigment-off")
    r.key("P")
    r.photo("islet-pigment-on")
    r.key("Y")
    r.barrier()
    r.click(.547056 * r.width, .516890 * r.height)
    r.cue("await", 2)
    r.mark(73)
    r.photo("return-tea")
    return r
