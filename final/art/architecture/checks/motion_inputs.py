"""One row per original survey and B5 integrated sample, in world metres."""
import csv
from pathlib import Path
import sys

A=Path(__file__).resolve().parents[1]


def read(table):
    with table.open(encoding='utf-8-sig') as f:
        return list(csv.DictReader(f))


def output(destination):
    late=set()
    for name in ['lanterns','channel']:
        lines=(A/'angles'/(name+'.txt')).read_text(encoding='utf-8').splitlines()
        late.update(line.split()[0] for line in lines if line and not line.startswith('#'))
    shots=read(A.parent/'survey/baseline.csv')
    shots.extend(row for row in read(A/'evidence/stations.csv')
                 if row['stage']=='B5' and row['frame'] not in late)
    with destination.open('w',encoding='utf-8') as f:
        for row in shots:
            print(*(row[key] for key in 'frame eye_x eye_y eye_z dir_x dir_y dir_z fov_y'.split()),file=f)
    print(len(shots),'poses including registered controls')


if __name__=='__main__':
    output(Path(sys.argv[1]))
