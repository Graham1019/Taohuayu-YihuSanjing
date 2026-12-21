"""Two measured crossing frames. World Y is up, Z is south. Distances in metres."""
from dataclasses import dataclass
import math


@dataclass(frozen=True)
class ShortArch:
    key: str
    origin: tuple
    axis: tuple
    north: float
    south: float
    crest: float
    cap: float
    half: float
    run: float
    width: float
    r: float
    level: float = 1.078
    spring: float = -.385
    rises: int = 6

    @property
    def side(self):
        return self.width - .082

    @property
    def out(self):
        return self.width + .108

    @property
    def foot(self):
        return self.half + self.run

    @property
    def vector(self):
        n = math.hypot(*self.axis)
        return tuple(d/n for d in self.axis)

    def world(self, x, y, z):
        a, b = self.vector
        u, v = self.origin
        return u+a*x-b*z, y, v+b*x+a*z

    def local(self, x, y, z):
        a, b = self.vector
        u, v = self.origin
        return a*(x-u)+b*(z-v), y, -b*(x-u)+a*(z-v)

    def floor(self, x):
        t = min(1., max(0., (abs(x)-self.half)/self.run))
        return self.crest + (self.level - self.crest) * t

    def stations(self, direction):
        """Keep the first two eastern stations constrained by the reverse view."""
        end = self.north if direction < 0 else self.south
        run = end - self.foot
        if run < 4.83:
            count = max(1, round(run/1.78))
            values = [self.foot + run*i/count for i in range(count+1)]
        else:
            count = round((run-3.45)/2.011)
            values = [self.foot, self.foot+1.39] + [
                self.foot+3.45+(run-3.45)*i/count for i in range(count+1)]
        return [direction*d for d in values]


EAST = ShortArch('east', (-1653.4306, -871.7632), (7.1995, 36.5472),
                 20.677, 19.858, 1.887, 2.471, .751, 1.803, 1.18, 1.765)
WEST = ShortArch('west', (-1764.4691, -881.277), (2.903, 16.76),
                 5.236, 13.331, 1.836, 2.406, .776, 1.744, 1.057, 1.684)

# Heights above the crest in the centre bay. The -Z face is a separate
# editable original (B1). The reverse member has a shallower measured panel.
TOPS = {-1: (.525, .212, .126), 1: (.507, .234, .145)}
