"""Bake 128 px glyphs. Source: github.com/lxgw/LxgwWenKai, LXGWWenKai-Medium.ttf (OFL)."""
import argparse
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
parser = argparse.ArgumentParser()
parser.add_argument("font", type=Path)
font = ImageFont.truetype(str(parser.parse_args().font), 115)
strings = """蘇堤春曉 曲院風荷 平湖秋月 斷橋殘雪 柳浪聞鶯 花港觀魚 雷峰夕照 雙峰插雲 南屏晚鐘 三潭印月
映波橋 鎖瀾橋 望山橋 壓堤橋 東浦橋 跨虹橋 斷橋 雷峰塔 淨慈禪寺 南屏晚鐘 平湖秋月 我心相印 雲水光中
柳浪聞鶯 西泠橋 迎薰閣 錦帶橋 鐘樓 大雄寶殿 淨 慈 禪 寺 西湖十景 茶 淨慈禪寺""".split()
atlas = Image.new("L", (1024, 2304))
draw = ImageDraw.Draw(atlas)
for i, text in enumerate(strings):
    for k, c in enumerate(text):
        x, y = (i%2)*512+64+128*k, (i//2)*128+64
        a,b,d,e = font.getbbox(c)
        draw.text((x-(d+a)//2,y-(b+e)//2), c, 255, font=font)
atlas.save(Path(__file__).resolve().parent.parent / "assets"/"plaques.png", optimize=True)
