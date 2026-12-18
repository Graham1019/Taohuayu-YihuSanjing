#!/usr/bin/env python3
"""实机验证取景、原幅留影、夕光调节与相机恢复。需 Python 3.10 以上和 Pillow。"""
from argparse import ArgumentParser
from pathlib import Path
import hashlib
import json
import math
import os
import re
import subprocess
import sys
import time

sys.dont_write_bytecode = True
from PIL import Image, ImageChops
from route import gestures, guide, interface, plates, upright


def store(file, value):
    file.write_text(json.dumps(value, indent=2, ensure_ascii=False, allow_nan=False) + "\n", encoding="utf8")


def read(file):
    return file.read_text(encoding="utf8")


def sha(file):
    return hashlib.sha256(file.read_bytes()).hexdigest()


def require(condition, note):
    if not condition:
        raise ValueError(note)


def relative(file, parent):
    return Path(os.path.relpath(file, parent)).as_posix()


def negatives():
    return [p.name for p in plates()] + ["tall-preview", "tall-negative", "snow-pin", "pond", "eco", "winter-start"]


def tracks():
    return dict(menu=interface(), upright=upright(), gestures=gestures(), guide=guide())


def collect(exe, logs, frames):
    shots = {}
    meta = dict(binary=sha(exe), photos=shots, processes=[], restores=[])
    require(os.access(exe, os.X_OK), "无法执行指定程序")

    def run(name, options, limit):
        print(name, flush=True)
        args = ["--hidden", "--silent", "--no-vsync", "--log", name + ".csv"] + options
        start = time.monotonic()
        with (logs / (name + ".log")).open("wb") as output:
            p = subprocess.run([str(exe)] + args, cwd=logs, stdout=output, stderr=subprocess.STDOUT,
                               timeout=limit, check=False)
        meta["processes"].append(dict(name=name, args=args, exit=p.returncode,
                                      seconds=round(time.monotonic() - start, 4)))
        store(logs / "capture.json", meta)
        require(p.returncode == 0, f"{name} 返回 {p.returncode}")

    for name, r in tracks().items():
        script = name + ".txt"
        (logs / script).write_text(r.script(), encoding="ascii")
        seconds = math.ceil(r.time) + {"menu":8, "guide":11}.get(name, 4)
        run(name, r.options + [
            "--width", str(r.width), "--height", str(r.height), "--seconds", str(seconds),
            "--replay", script, "--album", relative(frames / name / "photos", logs),
            "--stills", relative(frames / name / "ui", logs),
            "--capture", relative(frames / (name + "-initial.ppm"), logs)], 45 + seconds)
        events = read(logs / (name + ".csv.events"))
        names = re.findall(r"^\S+ (?:photo|plate retake-\w+) (.+?\.png)$", events, re.M)
        require(len(names) == len(r.photos), f"{name} 预期 {len(r.photos)} 张，收到 {len(names)} 张")
        for label, filename in zip(r.photos, names):
            shots[label] = f"{name}/photos/{Path(filename).name}"
        store(logs / "capture.json", meta)

    (frames / "restore").mkdir()
    for label in negatives():
        profile = (frames / shots[label]).with_suffix(".json")
        target = frames / "restore" / (label + ".ppm")
        meta["restores"].append(label)
        run("proof-" + label, ["--restore", relative(profile, logs), "--clean",
                               "--capture", relative(target, logs)], 35)
    require(sha(exe) == meta["binary"], "测试期间可执行文件发生变化")


def delta(a, b, max_mean=.5):
    with Image.open(a) as x, Image.open(b) as y:
        require(x.mode == y.mode == "RGB" and x.size == y.size, f"{a.name} 复拍尺寸或色彩模式不匹配")
        hist = ImageChops.difference(x, y).histogram()
        mean = sum(i % 256 * n for i, n in enumerate(hist)) / sum(hist)
        maximum = max(i % 256 for i, n in enumerate(hist) if n)
        count = sum(n for i, n in enumerate(hist) if i % 256)
        require(mean <= max_mean, f"{a.name} RGB 平均绝对差 {mean:.6g} 超过 {max_mean}")
        return dict(size=x.size, exact=count == 0, changed_channels=count, mean_abs=round(mean, 9),
                    peak=maximum, original_rgb=hashlib.sha256(x.tobytes()).hexdigest(),
                    other_rgb=hashlib.sha256(y.tobytes()).hexdigest())


def preview(full, ui, pose):
    # Derive the expected gate from the full-window negative. Comparing it to
    # a real UI frame also checks the orientation of glBlitFramebuffer.
    ratio = pose.width / pose.height

    def fit(x, y, w, h):
        a = min(w, math.floor(h * ratio + .5))
        b = min(h, math.floor(w / ratio + .5))
        return x + (w-a)//2, y + (h-b)//2, a, b

    with Image.open(full) as a, Image.open(ui) as b:
        fw, fh = a.size
        require(a.size == b.size, "取景框与全窗尺寸不一致 " + pose.name)
        unit = max(900/fh, 1280/fw)
        card = max(1., min(1.44, fh * unit / 1090))

        def gate(left, top):
            space = (left, top, fw*unit-left-36, fh*unit-top-109)
            if min(space[2:]) < 96 * unit:
                return 0, 0, 0, 0
            return fit(*[math.floor(z / unit + .5) for z in space])

        x, y, w, h = max(gate(467*card+36, 112), gate(36, 865*card+62), key=lambda g:g[2])
        left, top, sw, sh = fit(0, 0, fw, fh)
        bounds = left, top, left + sw, top + sh
        expected = a.transform((w,h), Image.Transform.EXTENT, bounds, resample=Image.Resampling.BILINEAR)
        actual = b.crop((x,y,x+w,y+h))
        # Ignore the narrow brass frame. No match search or registration.
        d = ImageChops.difference(expected, actual).crop((8,8,w-8,h-8))
        peak = max(hi for _, hi in d.getextrema())
        require(peak <= 4, f"{pose.name} 框内合成不一致，最大差 {peak}")
        for start in (x-5, x+w+2):
            border = b.crop((start,y+8,start+3,y+h-8))
            require(all(hi-lo <= 1 and hi < 28 for lo,hi in border.getextrema()), "框外透底 " + pose.name)
        return dict(source=[left,top,sw,sh], destination=[x,y,w,h], peak=peak)


def match(name, d, pose, original, size=None):
    require(d["profile_version"] >= 7 and d["place"] == "westlake" and
            d["plate_capture"] == original and d["last_bookmark"] == pose.name, name + " 场景或底片标记不符")
    target = [pose.width * 3, pose.height * 3] if original else size
    require(d["size"] == target, name + " 尺寸不匹配")
    require(math.dist(d["eye_m"], pose.eye) < .0007 and math.dist(d["forward"], pose.direction) < .00002,
            name + " 姿态不匹配")
    expected = pose.fov if original else pose.preview(*size)
    require(abs(d["vertical_fov_degrees"] - expected) < .0001 and
            abs(d["plate_fov_degrees"] - pose.fov) < .0001, name + " 视场不匹配")


def mood(name, d, pose):
    if pose:
        goal = [pose.season, pose.sky, pose.hour, pose.clearing, pose.twilight, pose.visibility]
    else:
        goal = [0, 1, 3, False, -1., 1.]
    state = [d[k] for k in ("season_target", "sky_id", "time_of_day_id",
                            "snow_clearing", "evening_target", "extinction_scale")]
    require(math.dist(state, goal) < .00001, f"{name} 时令 {state} 与 {goal} 不合")


def check(logs, frames):
    meta = json.loads(read(logs / "capture.json"))
    require(meta["restores"] == negatives(), "复拍记录不完整")
    expect = list(tracks()) + ["proof-" + name for name in negatives()]
    require([s["name"] for s in meta["processes"]] == expect, "缺少取景或独立复拍的程序记录")
    world = {}
    results = {"binary":meta["binary"]}
    total = 0
    for task in meta["processes"]:
        end = re.search(r"Completed frames=(\d+).*GL_errors=0", read(logs / (task["name"] + ".log")))
        require(task["exit"] == 0 and end, "缺少成功记录 " + task["name"])
        total += int(end[1])
    for name, route in tracks().items():
        for cue in route.cues:
            _, action, number, _ = cue.split()
            if action != "mark":
                continue
            file = frames / name / "ui" / (str(int(float(number))) + ".ppm")
            with Image.open(file) as image:
                require(image.size == (route.width, route.height), file.name + " 证据尺寸不符")
                image.load()
    for label, file in meta["photos"].items():
        png = frames / file
        d = world[label] = json.loads(read(png.with_suffix(".json")))
        with Image.open(png) as picture:
            require(picture.mode == "RGB" and list(picture.size) == d["size"], label + " PNG 尺寸不符")
            picture.verify()

    gallery = plates()
    poses = []
    for i, p in enumerate(gallery):
        before, after = world["pre-" + p.name], world[p.name]
        match("原幅 " + p.name, after, p, True)
        match("全窗 " + p.name, before, p, False, [1600, 900])
        mood(p.name + " 选机位", before, gallery[i-1] if i else None)
        mood(p.name + " 应用时令", after, p)
        for field in ("time_s", "weather_weights", "light_weights", "season_weights"):
            require(before[field] == after[field] == world["pre-" + gallery[0].name][field],
                    "暂停中发生了变化 " + field)
        poses.append(dict(id=p.name, size=after["size"], eye=after["eye_m"],
                          fov=after["vertical_fov_degrees"], light=after["evening_target"]))
    results["plates"] = poses

    for key in ("tall-direct", "tall-preview", "tall-negative"):
        match(key, world[key], gallery[6], key == "tall-negative", [763, 1151])
        mood(key, world[key], gallery[6])
    match("tall-switch", world["tall-switch"], gallery[2], True)
    results["portrait"] = {"size":[763, 1151], "fov":world["tall-direct"]["vertical_fov_degrees"],
                           "plate_fov":world["tall-negative"]["vertical_fov_degrees"]}
    proofs = {p.name:preview(frames / meta["photos"]["pre-" + p.name],
                             frames / "menu" / "ui" / f"{i+10}.ppm", p)
              for i, p in enumerate(gallery)}
    proofs["upright"] = preview(frames / meta["photos"]["tall-direct"],
                                frames / "upright" / "ui" / "41.ppm", gallery[6])
    results["preview_rectangles"] = proofs

    checks = read(logs / "gestures.csv.events")
    require(not re.search(r"travel retake-", checks), "过期或拖出再返回的按钮触发了选景")
    moves = [float(s) for s in re.findall(r" evening ([0-9.]+)", checks)]
    require(len(moves) == 6 and math.dist(moves, [0., .15, .36, .68, 1., .36]) < .001,
            "未按标尺连续拖动 " + str(moves))
    start = gallery[5]
    for name, snow, light, sky in [("after-drag", start.clearing, 1, start.sky), ("snow-pin", True, .36, 3),
                                   ("snow-fall", False, .36, 3)]:
        d = world[name]
        require(d["snow_clearing"] == snow and abs(d["evening_target"] - light) < .0001 and
                d["season_target"] == start.season and d["sky_id"] == sky, "时令轴干扰 " + name)
    points = re.findall(r"press hit 2 px (\d+) (\d+)", checks)
    require(len(points) == 2 and points[0] == points[1], "点水未命中同一深度像素")
    hits = [(float(x), float(z)) for x,z in re.findall(r"westlake tap (\S+) (\S+)", checks)]
    require(len(hits) == 2 and math.dist(*hits) < .08, "取景框水面拾取出现偏移或透传 " + str(hits))
    require("activate stress" in checks and checks.count("activate westlake") >= 2, "F3 切换或返回缺失")
    for key in ("pond", "eco", "before-range", "after-range"):
        match(key, world[key], gallery[5], True)
    require(world["eco"]["samples"] == 0 and world["eco"]["eco"] and world["eco"]["focus_m"] > 0,
            "对焦或画质切换失败")
    results.update(taps=hits, tap_pixel=list(map(int, points[0])), tap_gap_m=math.dist(*hits), slider=moves, regular_frames=total,
                   photos=len(world), processes=len(meta["processes"]))

    events = read(logs / "guide.csv.events")
    for text in ("visitors off", "westlake tour start", "lens track retake-O07", "chart open",
                 "chart close", "passage 1 settled", "passage 2 settled"):
        require(text in events, "缺少导览记录 " + text)
    require(events.count("westlake tour takeover") == 2, "导览接管次数")
    for status in ("off", "on"):
        d = world["islet-pigment-" + status]
        require(d["place"] == "islet" and d["pigment"] == (status == "on"), "岛上 P 朱砂切换")
    d = world["return-tea"]
    require(d["place"] == "westlake" and not d["bridge_visitors"] and d["last_bookmark"] == "tea",
            "从桃花屿返回西湖后茶席或游人状态丢失")
    match("winter-start", world["winter-start"], gallery[3], True)
    mood("winter-start", world["winter-start"], gallery[3])

    pairs = {}
    for first, second in (("tall-direct", "tall-preview"), ("inset", "guide-off")):
        pairs[first] = delta(frames / meta["photos"][first], frames / meta["photos"][second], .12)
    results["preview_vs_window"] = pairs
    results["restores"] = {key:delta(frames / meta["photos"][key], frames / "restore" / (key + ".ppm"))
                            for key in meta["restores"]}
    results["passed"] = True
    store(logs / "summary.json", results)
    top = max(entry["mean_abs"] for entry in results["restores"].values())
    exact = sum(int(entry["exact"]) for entry in results["restores"].values())
    lines = [
        "# 湖山取景实机回归", "",
        f"可执行文件 SHA-256 为 `{results['binary']}`。全部 {results['processes']} 个独立进程共绘制 {total:,} 个窗口帧，日志的 GL 错误计数均为零。",
        "",
        f"按 Z 打开湖山面板并单击取景。{len(gallery)} 个真实按钮依次选景，逐张核对相机、视场、时令及输出分辨率。暂停状态下换机位保留此前时令。X 导出整窗，Enter 另绘制原图宽高各三倍的干净画面。",
        "",
        f"核对 {len(proofs)} 幅取景框。按画幅和窗口比例从整窗照片推算预览，再对照真实界面。除去 8 像素边框，最大的单通道差为 {max(p['peak'] for p in proofs.values())}/255，两侧遮罩均无透底。预览与整窗点水命中同一深度像素。",
        "",
        f"另以 763 × 1151 竖窗取雷峰横幅。滑动晚霞标尺六次，切换雪霁与飞雪。取景台与全窗对同一处花港池面各点一次，世界坐标差 {results['tap_gap_m']:.4f} 米，两次之间水面仍在动。切换显隐、拖出后松手和点击框外底色均未触发意外选景或额外点水。已核对对焦、均衡档、同帧 Enter 与 F3，及从压力场返回。",
        "",
        "从断桥启动，切换桥上游人。从原面板进入十景导览和此景运镜，用 F4 和 F9 分别接管。开合游湖图，返回桃花屿，确认 P 仍控制题石朱砂，点壶重回茶席后保留游人选择。",
        "",
        f"共写入 {len(world)} 组照片与底片，其中 {len(meta['restores'])} 组在新进程恢复。{exact} 组 RGB 逐字节相同，最大的逐张平均通道绝对差为 {top:.9g} / 255。同一暂停画面切换预览及取景框的 X 照片也已比对。照片和复拍帧均按完整尺寸比较。",
        "",
        "这些记录来自同一台机器的隐藏窗口和回放输入。点击、按键与移动经过游览器原有回调处理。复拍差异按未压缩 RGB 比较，不用于估算帧率。其他显卡、驱动和真实系统点击需另测。",
    ]
    (logs / "summary.md").write_text("\n".join(lines) + "\n", encoding="utf8")
    print("\n".join(lines))


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--exe", type=Path)
    parser.add_argument("--logs", type=Path, required=True)
    parser.add_argument("--frames", type=Path, required=True)
    parser.add_argument("--check-only", action="store_true")
    opts = parser.parse_args()
    logs, frames = opts.logs.resolve(), opts.frames.resolve()
    if not opts.check_only:
        if not opts.exe or not opts.exe.is_file():
            parser.error("缺少可执行文件。")
        if logs == frames or logs in frames.parents or frames in logs.parents:
            parser.error("日志、原始帧请放在独立目录。")
        for path in [logs, frames]:
            if path.exists() and (not path.is_dir() or any(path.iterdir())):
                parser.error("请为新记录指定空目录。")
            path.mkdir(parents=True, exist_ok=True)
        collect(opts.exe.resolve(), logs, frames)
    check(logs, frames)


if __name__ == "__main__":
    main()
