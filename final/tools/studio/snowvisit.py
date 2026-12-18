"""Land on the north promenade, walk past the seat and look back down."""
from pathlib import Path
from stroll import Visit
import sys
if __name__=='__main__':
    a=Visit();a.cue('await');a.wait(.4)
    a.key('G',.52);a.label(401,'沿岸着地')
    a.turn(.81,-.209,.325);a.wait(.25);a.label(402,'转向与沿堤')
    a.change('A',True);a.wait(.595);a.change('A',False);a.wait(.062)
    a.change('W',True);a.wait(1.472);a.label(403,'经过前')
    a.wait(1.849);a.change('W',False);a.wait(.178);a.label(404,'经过后')
    a.turn(1.124,.479,.032,start=.19);a.label(405,'座后')
    a.turn(1.126,.47,.127,start=.24);a.wait(.417);a.label(406,'痕迹')
    a.key(32,.92);a.label(407,'暂停')
    a.wait(.656);a.key(32,.72);a.label(408,'恢复')
    a.wait(1.34);a.label(409,'积雪')
    a.wait(.18);a.key(256)
    Path(sys.argv[1]).write_text(a.text())
