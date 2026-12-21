#!/usr/bin/env python3
"""Photograph a walked trail, restart the app and isolate its contribution."""
from argparse import ArgumentParser
from pathlib import Path
import json
import math
import re
import subprocess
import sys
import time

from PIL import Image, ImageChops

sys.dont_write_bytecode = True
from route import Replay
from run import delta, read, require, sha, store


def approach(weather):
    r = Replay(1600, 900, ["--lake", "duanqiao-walk", "--season", "3",
                           "--weather", str(weather), "--hour", "0"])
    r.key("G")
    r.cue("move", .018, .248)
    r.cue("button", 0, 1)
    r.cue("key", 87, 1, 3.54)
    r.cue("key", 87, 0, .04)
    # Left drag to look back. Do not fly or change time during the walk.
    for i in range(69):
        x = i / 68
        x = x*x*(3 - 2*x)
        r.cue("move", .018+.833*x, .248+.423*x, .015)
    r.cue("button", 0, 0)
    r.key(32)
    r.photo("trail")
    return r


def difference(a, b):
    with Image.open(a) as x, Image.open(b) as y:
        diff = ImageChops.difference(x,y)
        peak = max(hi for _,hi in diff.getextrema())
        count = sum(sum(b[i] for i in range(4,256)) for b in (layer.histogram() for layer in diff.split()))
        return dict(peak=peak, channels_over_3=count, box=diff.getbbox())


def test(exe, output):
    output.mkdir(parents=True, exist_ok=False)
    evidence = dict(exe_sha256=sha(exe), calls=[], comparisons={})

    def run(name, args, bad=False):
        start = time.perf_counter()
        args = ["--hidden", "--no-vsync", "--clean", "--silent"] + args
        log = output / (name+".log")
        with log.open("wb") as out:
            rc = subprocess.run([str(exe)]+args, stdout=out, stderr=subprocess.STDOUT, cwd=output,
                                timeout=75, check=False).returncode
        evidence["calls"].append(dict(name=name, args=args, exit=rc, seconds=round(time.perf_counter()-start,4)))
        if bad:
            require(rc != 0 and "Unsupported West Lake photo profile: footprint" in read(log) and
                    not (output / (name+".ppm")).exists(), "未拒绝损坏足迹 " + name)
        else:
            require(rc == 0 and re.search(r"Completed frames=\d+.*GL_errors=0", read(log)), name+" 未完成")
        store(output/"results.json", evidence)

    for weather, label in [(3, "snow"), (1, "rain"), (0, "clear")]:
        r = approach(weather)
        (output / (label+".txt")).write_text(r.script(),encoding="ascii")
        run(label,r.options + ["--width",str(r.width),"--height",str(r.height),
            "--replay",label+".txt","--seconds",str(math.ceil(r.time)+1),
            "--log",label+".csv","--album",label])
        images = list((output/label).glob("*.png"))
        require(len(images)==1, label+" 留影数量不符")
        photo = images[0]
        profile = photo.with_suffix(".json")
        d = json.loads(read(profile))
        key = "footprints_xyz_toe_side_snow_wet"
        steps = d[key]
        require(d["profile_version"]>=8 and d["walking"] and 0<=d["gait_phase"]<=1, label+" 步态信息缺失")
        if weather:
            require(7<=len(steps)<=10, label+" 步数越界")
            for i,s in enumerate(steps):
                require(abs(math.hypot(*s[3:5])-1)<.001 and s[5]==(-1)**i, label+" 左右脚或足向")
                if i:
                    require(.591<math.dist(s[:3],steps[i-1][:3])<.807, label+" 步幅越界")
                require(s[6 if weather==3 else 7]>.002, label+" 无湿度或积雪")
        else:
            require(not steps, "干石留下假印")
        run("repeat-"+label,["--restore",profile.relative_to(output).as_posix(),"--capture","repeat-"+label+".ppm"])
        paired = delta(photo,output/("repeat-"+label+".ppm"))
        # V7 has the identical pose and weather, without a per-walker trail.
        old = {k:v for k,v in d.items() if k not in (key,"right_print","gait_phase")}
        old["profile_version"]=7
        def negative(name,data,reject=False):
            text="{\n"+",\n".join("  "+json.dumps(k)+": "+json.dumps(v) for k,v in data.items())+"\n}\n"
            (output/(name+".json")).write_text(text,encoding="utf8")
            run(name,["--restore",name+".json","--capture",name+".ppm"],reject)
        negative("old-"+label,old)
        diff = difference(output/("repeat-"+label+".ppm"),output/("old-"+label+".ppm"))
        require((147 if weather==3 else 10)<diff["channels_over_3"]<r.width*r.height*.175 if weather
                else diff["channels_over_3"]==0, label+" 消融前后足印像素异常")
        evidence["comparisons"][label]=dict(steps=len(steps), restored=paired, trail_only=diff,
            photo=photo.relative_to(output).as_posix(), sha256=sha(photo))
        if weather==3:
            negative("bad-axis",{**d,key:[steps[0][:3]+[0,0]+steps[0][5:]]},True)
            negative("bad-count",{**d,key:[steps[0]]*97},True)
        print(label,evidence["comparisons"][label],flush=True)
    require(evidence["exe_sha256"]==sha(exe),"测试时程序发生变化")
    evidence["passed"]=True
    store(output/"results.json",evidence)


if __name__=="__main__":
    p = ArgumentParser()
    p.add_argument("--exe",type=Path,required=True)
    p.add_argument("--out",type=Path,required=True)
    a=p.parse_args()
    test(a.exe.resolve(),a.out.resolve())
