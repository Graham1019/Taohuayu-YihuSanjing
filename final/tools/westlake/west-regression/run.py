#!/usr/bin/env python3
"""独立西湖游览回归，Mac、1920×1080、真实隐藏 OpenGL 窗口。"""
import argparse
import datetime
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import time

sys.dont_write_bytecode = True
from route import itinerary


def save(path, value):
    path.write_text(json.dumps(value, ensure_ascii=False, indent=2, allow_nan=False) + "\n", encoding="utf-8")


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def collect(exe, logs, frames):
    def rel(p):
        return Path(os.path.relpath(p, logs)).as_posix()
    route = itinerary()
    route.write(logs / "visit.txt")
    meta = dict(started_utc=datetime.datetime.now(datetime.timezone.utc).isoformat(),
                executable=exe.name, sha256=digest(exe), photos=route.photos, marks=route.marks,
                transitions=route.transitions, runs=[], pairs=[])
    end = time.monotonic() + 205

    def run(name, args, deadline):
        args = ["--hidden", "--silent", "--no-vsync", "--log", name + ".csv"] + args
        start = time.monotonic()
        item = dict(name=name, args=args)
        meta["runs"].append(item)
        print("采集", name, flush=True)
        try:
            with (logs / (name + ".log")).open("wb") as stream:
                p = subprocess.run([str(exe)] + args, cwd=logs, stdout=stream, stderr=subprocess.STDOUT,
                                   timeout=max(.01, min(deadline, end - start)), check=False)
                item["exit"] = p.returncode
        except subprocess.TimeoutExpired:
            item["exit"] = "timeout"
        item["wall_s"] = round(time.monotonic() - start, 3)
        save(logs / "capture.json", meta)
        if item["exit"] != 0:
            raise RuntimeError(f"{name} 运行中断，请检查 {name}.log")

    album = frames / "photos"
    run("visit", ["--width", "1920", "--height", "1080", "--replay", "visit.txt", "--seconds", "78",
                  "--stills", rel(frames / "stills"), "--album", rel(album)], 90)
    lines = (logs / "visit.csv.events").read_text(encoding="utf-8").splitlines()
    originals = [Path(s.split(" photo ", 1)[1]).name for s in lines if " photo " in s]
    if len(originals) != len(route.photos):
        raise RuntimeError(f"需 {len(route.photos)} 组 X 照片，实际 {len(originals)} 组，请检查 visit.csv.events")
    (frames / "restore").mkdir()
    for mark, original in zip(route.photos, originals):
        name = f"restore-{mark}"
        item = dict(mark=mark, original=original, restored=f"restore/{mark}.ppm")
        meta["pairs"].append(item)
        profile = (album / original).with_suffix(".json")
        run(name, ["--restore", rel(profile), "--clean", "--capture", rel(frames / item["restored"])], 20)
    meta["same_binary"] = meta["sha256"] == digest(exe)
    save(logs / "capture.json", meta)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--exe", type=Path)
    p.add_argument("--logs", type=Path, required=True)
    p.add_argument("--frames", type=Path, required=True)
    p.add_argument("--check-only", action="store_true")
    ns = p.parse_args()
    logs, frames = ns.logs.resolve(), ns.frames.resolve()
    if logs == frames or logs in frames.parents or frames in logs.parents:
        p.error("请指定两个互不嵌套的目录")
    if not ns.check_only:
        if not ns.exe or not ns.exe.is_file() or not os.access(ns.exe, os.X_OK):
            p.error("请用 --exe 指定可执行文件")
        if any(x.exists() and (not x.is_dir() or any(x.iterdir())) for x in (logs, frames)):
            p.error("采集需要两个全新或空目录")
        for x in (logs, frames):
            x.mkdir(parents=True, exist_ok=True)
    elif not (logs / "capture.json").is_file() or not frames.is_dir():
        p.error("未找到已有记录")
    try:
        if not ns.check_only:
            collect(ns.exe.resolve(), logs, frames)
        from audit import analyse
        return analyse(logs, frames)
    except Exception as ex:
        text = str(ex).replace(str(logs), ".").replace(str(frames), os.path.relpath(frames, logs))
        if ns.exe:
            text = text.replace(str(ns.exe.resolve().parent), "<程序目录>")
        print(text, file=sys.stderr)
        save(logs / "summary.json", dict(passed=False, error=text))
        (logs / "summary.md").write_text("# 西湖游览回归未完成\n\n" + text + "\n", encoding="utf-8")
        return 2


if __name__ == "__main__":
    sys.exit(main())
