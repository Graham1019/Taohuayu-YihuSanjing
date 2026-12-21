"""Write a repeatable local walking, waterline and overhead test slate to stdout."""
from short_arch import EAST, WEST

CHECKS = [
    ('from-pond', EAST, (1.6,1.46,-8.15), (0,1.19,0), 35),
    ('reverse', EAST, (3.9,1.07,6.56), (0,1.12,0), 36),
    ('soffit', EAST, (-.66,.36,-1.18), (.33,1.01,1.85), 68),
    ('spring', EAST, (-3.12,.51,-2.72), (-1.55,.49,-1.02), 47),
    ('step', EAST, (-3.68,2.65,.49), (0,1.95,-.22), 51),
    ('shoulder', EAST, (2.83,2.04,-2.11), (1.52,1.91,-1.15), 38),
    ('crown', EAST, (.24,2.89,.03), (.01,2.23,-1.18), 48),
    ('through', EAST, (1.73,1.742,-2.08), (1.58,1.70,-.55), 32),
    ('pier', EAST, (-6.6,.56,-3.21), (-4.72,.60,-.18), 48),
    ('rear', WEST, (-1.31,1.02,-6.24), (.0,1.13,0), 39),
    ('walk-west', WEST, (-2.91,2.72,-.32), (1.74,1.81,.31), 51),
]


def shot(name, arch, eye, aim, vfov, color=0, season=2, weather=0, hour=0):
    tag = 'qy-' + name + ('-clay' if color == 1 else '')
    coords = ' '.join(f'{v:.8f}' for v in (*arch.world(*eye),*arch.world(*aim)))
    return f'{tag} @ {season} {weather} {hour} {color} 6.37 {coords} {vfov} empty'


if __name__ == '__main__':
    for row in CHECKS:
        print(shot(*row))
        print(shot(*row, color=1))
    for label, idx, season, weather, hour in [
        ('rain',1,1,1,0), ('wet-vault',2,2,1,0), ('evening',0,2,0,1),
        ('snow',4,3,3,0), ('mist',9,1,2,0), ('moon',0,2,0,2)]:
        print(shot(label,*CHECKS[idx][1:],season=season,weather=weather,hour=hour))
