"""Deterministic input schedules for the unmodified visitor handlers.
All events use existing key codes and normalized pointer coordinates.
Durations govern input only. Camera motion, exposure, bridge collisions,
sailing and the crossing clock continue to belong to the application.
"""
import math,sys,argparse
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'westlake/west-regression'))
from route import Track
class Visit(Track):
    def label(self,n,text):
        self.marks[n]=text
        self.cue('mark',n)
    def change(self,code,pressed):
        self.cue('key',ord(code) if isinstance(code,str) else code,int(pressed))
    def turn(self,duration,x,y,*,start=.5,height=.5):
        self.cue('move',start,height)
        self.wait(.051)
        self.cue('button',0,1)
        self.wait(.032)
        n=math.ceil(duration*100)
        for j in range(1,n+1):
            t=j/n
            t=t*t*(3.-2.*t)
            self.wait(duration/n)
            self.cue('move',start+x*t,height+y*t)
        self.wait(.044)
        self.cue('button',0,0)
        self.wait(.055)

def quay():
    a=Visit()
    a.cue('await',0)
    a.wait(.25)
    a.label(201,'原曲院机位')
    a.wait(.36)
    a.key('J',.40)
    a.label(202,'临水台面')
    a.change('W',True)
    a.wait(1.11)
    a.turn(1.41,0,.105)
    a.label(203,'台前茶座')
    a.wait(1.79)
    a.label(204,'登台')
    a.wait(1.48)
    a.label(205,'进入木扇间')
    a.wait(1.53)
    a.change('W',False)
    a.label(206,'阁心')
    a.wait(.44)
    a.turn(2.22,-.47,.012,start=.76)
    a.wait(.46)
    a.label(207,'南向格扇')
    a.wait(.62)
    a.key('N',.6)
    a.label(208,'荷间')
    a.wait(.25)
    a.cue('move',.56,.786)
    a.wait(.08)
    a.cue('button',1,1)
    for _ in range(68):
        a.wait(.01);a.cue('gust',-.005,.002)
    a.cue('button',1,0)
    a.wait(.24)
    a.label(209,'荷塘拂风')
    a.wait(.4)
    a.key('O',.37)
    a.label(210,'上舟')
    a.change('W',True)
    a.wait(3.42)
    a.change('W',False)
    a.label(211,'舟行')
    a.wait(.55)
    a.key('G',.7)
    a.label(212,'上岸')
    a.wait(.38)
    a.key(256)
    return a

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('output',type=Path)
    args=p.parse_args()
    a=quay()
    args.output.parent.mkdir(parents=True,exist_ok=True)
    args.output.write_text(a.text(),encoding='utf-8')
    print(len(a.events),'events',round(a.t,2),'seconds')
