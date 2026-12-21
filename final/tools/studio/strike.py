"""Probe the actual West Lake bell with normalized 16:9 mouse and keyboard events."""
from pathlib import Path
from stroll import Visit
import sys
if __name__=='__main__':
    a=Visit()
    a.cue('await')
    a.wait(.33)
    a.label(301,'落槌前')
    # Through the space between the ropes and below the mallet.
    a.click((.275,.525));a.click((.333,.809))
    # Cross the drag tolerance then return. Zero net displacement.
    a.turn(.174,.018,0,start=.645,height=.39)
    a.turn(.174,-.018,0,start=.663,height=.39)
    a.label(302,'往复小拖动')
    a.click((.314,.661),.305)
    a.label(303,'悬木后拉')
    a.wait(.964)
    a.label(304,'初触')
    a.wait(.367)
    a.label(305,'回弹')
    a.click((.64,.357))
    a.wait(7.65)
    a.click((.638,.374))
    a.wait(1.35)
    a.label(306,'点击钟身')
    a.wait(8.1)
    a.key('F')
    a.wait(1.51)
    a.label(307,'F 键')
    a.wait(.17)
    a.key(256)
    Path(sys.argv[1]).write_text(a.text())
