"""Bake the WenKai inscriptions and project the separately authored Fangsong tablet.

Supply LXGWWenKai-Medium.ttf (OFL). The three gilt cells come from the cooked
east board. See art/architecture/Quyuan.md for credits and regeneration.
"""
import argparse
from pathlib import Path
from imprint import imprint
from PIL import Image, ImageDraw, ImageFont
parser = argparse.ArgumentParser()
parser.add_argument("font", type=Path)
path = str(parser.parse_args().font)
font = ImageFont.truetype(path, 115)
strings = """蘇堤春曉 曲院風荷 平湖秋月 斷橋殘雪 柳浪聞鶯 花港觀魚 雷峰夕照 雙峰插雲 南屏晚鐘 三潭印月
映波橋 鎖瀾橋 望山橋 壓堤橋 東浦橋 跨虹橋 斷橋 雷峰塔 淨慈禪寺 南屏晚鐘 平湖秋月 我心相印 雲水光中
柳浪聞鶯 西泠橋 迎薰閣 錦帶橋 鐘樓 大雄寶殿 淨 慈 禪 寺 西湖十景 茶 勅建淨慈禪寺""".split()
atlas = Image.new("L", (1024, 3072))
draw = ImageDraw.Draw(atlas)
for i, text in enumerate(strings):
    for k, c in enumerate(text):
        # Right-hand column first. The six characters of the mountain
        # gate share the last row with the single character "tea".
        assert bytes(font.getmask(c)) != bytes(font.getmask("\u0378")), "glyph missing "+c
        x, y = (128 if i==35 else (i%2)*512)+64+128*k, (i//2)*128+64
        a,b,d,e = font.getbbox(c)
        draw.text((x-(d+a)//2,y-(b+e)//2), c, 255, font=font)
# A typeset study of chapter headings, not a rubbing of the historic bell.
# Traditional chapter names of the Lotus Sutra, Kumārajīva recension T0262.
topics = """序 方便 譬喻 信解 藥草喻 授記 化城喻 五百弟子受記 授學無學人記 法師
見寶塔 提婆達多 勸持 安樂行 從地涌出 如來壽量 分別功德 隨喜功德 法師功德
常不輕菩薩 如來神力 囑累 藥王菩薩本事 妙音菩薩 觀世音菩薩普門 陀羅尼 妙莊嚴王本事 普賢菩薩勸發""".split()
assert len(topics) == 28
digits = " 一二三四五六七八九"
small = ImageFont.truetype(path, 33)
def ordinal(n):
    return ("二十" if n>=20 else "十" if n>=10 else "") + digits[n%10].strip()
for i, title in enumerate(topics):
    text = "妙法蓮華經" + title + "品第" + ordinal(i+1)
    assert len(text)<=18
    for k,c in enumerate(text):
        assert bytes(small.getmask(c)) != bytes(small.getmask("\u0378")), "glyph missing "+c
        x, y = 26+(27-i)*36, 2322+36*k
        a,b,d,e = small.getbbox(c)
        draw.text((x-(a+d)//2,y-(b+e)//2), c, 255, font=small)
assets = Path(__file__).resolve().parents[1] / "assets"
imprint(atlas, assets/"studio/architecture/qy-board.wlm")
atlas.save(assets/"plaques.png", optimize=True)
