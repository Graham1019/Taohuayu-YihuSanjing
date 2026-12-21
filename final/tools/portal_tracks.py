"""Write visitor gestures, never camera matrices or scene changes.

Use --replay with the ordinary executable at 16:9. The artistic film and
measurements have no waits, cuts, fixed timesteps or scripted transitions.
"""
import argparse
import math
from pathlib import Path


class Track:
    def __init__(self):
        self.events = []
        self.pos = (.72, .69)

    def cue(self, t, action, x, y=0):
        self.events.append((t, action, x, y))

    def key(self, t, k, duration=.082):
        code = ord(k) if isinstance(k, str) else k
        self.cue(t, "key", code, 1)
        self.cue(t + duration, "key", code, 0)

    def button(self, t, duration=.119, button=0):
        self.cue(t, "button", button, 1)
        self.cue(t + duration, "button", button, 0)

    def move(self, t, pos, duration=0., arc=0.):
        a, b = self.pos
        count = max(1, round(144 * duration))
        for j in range(1, count + 1):
            u = j / count
            h = u*u*(3-2*u)
            self.cue(t + duration * u, "move", a + h*(pos[0]-a),
                     b + h*(pos[1]-b) + arc * math.sin(math.pi*h))
        self.pos = pos

    def gust(self, t, duration, displacement, vertical=0.):
        prev = 0
        count = max(1, round(144 * duration))
        for j in range(1, count + 1):
            u = j / count
            h = u*u*(3-2*u)
            self.cue(t + u*duration, "gust", displacement*(h-prev), vertical*(h-prev))
            prev = h

    def save(self, filename):
        with filename.open("w", encoding="ascii") as out:
            out.write("# seconds   action   x or key/button   y or pressed\n")
            for t, action, x, y in sorted(self.events, key=lambda e: e[0]):
                out.write(f"{t:.6f} {action} {x:.8f} {y:.8f}\n")


def film():
    t = Track()
    t.move(0, (.72, .69))
    t.move(.78, (.375, .50), 1.19, -.061)
    t.move(3.18, (.29, .40), .78, .012)
    t.key(4.05, 296)  # F7
    t.move(4.33, (.375, .50), .73)
    t.button(5.54, 3.16)
    t.move(5.61, (.302, .444), 1.26, .006)
    t.move(6.94, (.409, .523), 1.68, -.009)
    t.move(8.82, (.380, .512), .58)
    t.button(10.46)
    t.move(12.95, (.281, .522), .80, -.026)
    t.move(14.62, (.61, .56), .99, .043)
    t.key(15.08, "B")
    t.key(18.12, "H")
    t.key(18.57, "W", 3.86)
    t.button(20.45, 3.94)
    t.move(20.53, (.715, .463), 3.74, .008)
    t.key(25.10, "H")
    t.button(25.61, 3.37, button=1)
    t.gust(25.71, 1.46, -.89, -.21)
    t.gust(27.21, 1.66, 1.13, .08)
    t.move(29.26, (.858, .399), .76)
    # Back diagonally through the meadow. Turn to the gate in three-quarter
    # view so its thickness and all three glyphs stay legible together.
    t.key(29.39, "S", 2.82)
    t.key(29.39, "D", 2.82)
    t.button(30.33, 4.95)
    t.move(30.39, (.587, .505), 4.86, -.013)
    t.move(35.85, (.258, .5), 1.25, -.052)
    t.button(38.14)
    t.move(40.84, (.72, .58), .87)
    t.key(42.61, "5")
    t.move(43.14, (.45, .38), .82)
    t.key(44.70, "L")
    t.key(45.19, "P")
    t.key(47.22, "P")
    t.key(47.63, 296)  # drop inspection lighting without changing season
    t.button(48.69)
    t.move(51.21, (.77, .44), .83)
    t.key(53.14, "1")
    t.move(54.62, (.281, .522), 1.17, .051)
    t.button(56.81)
    t.move(59.45, (.24, .67), .85)
    t.key(60.86, "1")
    t.key(61.26, "H")
    return t


def cycles(trips):
    t = Track()
    for i in range(trips * 2):
        at = 3.0 + i*2.72
        t.move(at - .32, (.281, .522) if i % 2 else (.375, .50))
        t.button(at, .073)
        if i == 1:
            t.key(at - .409, "B")
    return t


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("folder", type=Path)
    args = ap.parse_args()
    args.folder.mkdir(parents=True, exist_ok=True)
    for tag, pos in (("off", (.61, .57)), ("hover", (.375, .50))):
        track = Track()
        track.move(0, pos)
        track.save(args.folder / (tag + ".txt"))
    film().save(args.folder / "film.txt")
    cycles(20).save(args.folder / "twenty.txt")
    cycles(3).save(args.folder / "three.txt")
    print("Film 65s, twenty round trips 113s, three round trips 20s")
