"""Bake the UI glyphs from Noto Sans SC. Runtime reads the atlas and metrics only."""
from pathlib import Path
import re, sys, hashlib
from PIL import Image, ImageDraw, ImageFont

root=Path(__file__).resolve().parents[1]
ttf=Path(sys.argv[1])
if hashlib.sha256(ttf.read_bytes()).hexdigest()!='a3041811a78c361b1de50f953c805e0244951c21c5bd412f7232ef0d899af0da':
    raise ValueError("expected the Noto Sans SC source in final/vendor/README.md")
chars=set(chr(i) for i in range(32,127))
for f in (root/'src').glob('*'):
    if f.suffix not in {'.cpp','.inl'}: continue
    for line in re.findall(r'U"([^"\n]+)"',f.read_text(encoding="utf8")):
        chars.update(line)
font=ImageFont.truetype(str(ttf),52)
font.set_variation_by_axes([520])
cell=72
img=Image.new("L",(cell*16,cell*((len(chars)+15)//16)))
draw=ImageDraw.Draw(img)
with (root/'assets'/'type.txt').open('w',encoding='ascii',newline='\n') as f:
    for i,c in enumerate(sorted(chars)):
        x=i%16*cell
        y=i//16*cell
        draw.text((x+6,y+47),c,fill=255,font=font,anchor='ls')
        print(ord(c),x,y,round(font.getlength(c),3),file=f)
img.save(root/'assets'/'type.png',optimize=True)
print(img.size,len(chars),'glyphs')
