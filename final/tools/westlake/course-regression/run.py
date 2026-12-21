#!/usr/bin/env python3
"""原作业验收辅助。只调用成品 CLI，输出 UTF-8 证据和判据。"""
import argparse
import datetime
import hashlib
import json
import os
from pathlib import Path
import platform
import subprocess
import sys
import time

sys.dont_write_bytecode = True
SIZE = (960, 540)
DURATION_LIMIT = 210


def save_json(path, obj):
    path.write_text(json.dumps(obj, ensure_ascii=False, indent=2, allow_nan=False) + "\n", encoding="utf-8")


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


class Track:
    """秒数按墙钟计，鼠标坐标以逻辑窗口宽高归一化。"""
    def __init__(self, duration, full=False):
        self.duration, self.full = duration, full
        self.rows, self.marks = [], {}

    def add(self, at, action, x, y=0):
        self.rows.append((at, action, x, y))

    def key(self, at, code, length=.05):
        value = ord(code) if isinstance(code, str) else code
        self.add(at, "key", value, 1)
        self.add(at + length, "key", value, 0)

    def mark(self, at, index, label):
        self.add(at, "mark", index)
        self.marks[str(index)] = [at, label]

    def gust(self, at, seconds, dx, dy):
        # 每个输入样本都只提交位移，模拟帧率独立。dx、dy 为每秒跨过的窗口比例。
        count = round(seconds * 120)
        for i in range(1, count + 1):
            self.add(at + i / 120, "gust", dx / 120, dy / 120)

    def drag(self, at, dx, dy):
        self.add(at, "move", .6, .4)
        self.add(at + .04, "button", 0, 1)
        for i in range(1, 26):
            self.add(at + .04 + i * .01, "move", .6 + i * dx / 25, .4 + i * dy / 25)
        self.add(at + .34, "button", 0, 0)

    def text(self):
        return "# elapsed_s  action  x  y\n" + "".join(
            f"{s:.6f} {a} {x:.9g} {y:.9g}\n" for s, a, x, y in sorted(self.rows, key=lambda t: t[0]))


def experiments():
    b = Track(18.9)
    b.mark(.25, 101, "含苞")
    b.key(.5, "B")
    b.key(2.2, "B")
    b.mark(3.9, 102, "初开")
    b.mark(6.3, 103, "渐开")
    b.mark(10.5, 104, "盛花")
    b.key(10.8, "2")
    b.mark(11.4, 105, "送风前")
    b.add(11.55, "move", .45, .5)
    b.add(11.6, "button", 1, 1)
    b.gust(11.65, 1, .20, 0)
    b.mark(12.5, 106, "慢右拖")
    b.gust(12.65, 1, .94, 0)
    b.add(12.78, "button", 0, 1)
    b.add(13.36, "button", 0, 0)
    b.mark(13.5, 107, "快右拖")
    b.gust(13.65, 1, -.94, 0)
    b.mark(14.5, 108, "反向")
    b.gust(14.65, 1, 0, -.90)
    b.mark(15.5, 109, "向前")
    b.add(15.7, "button", 1, 0)
    b.mark(17.85, 110, "停风")
    b.key(18.05, "R")
    b.mark(18.6, 111, "重放花期")

    p = Track(6.8, True)
    p.key(.20, 32)
    for i, (key, label) in enumerate([
        ("3", "花正"), ("8", "花背"), (",", "花侧"), ("3", "花自然光"),
        ("L", "花斜光"), ("L", "花透射开"), ("T", "花透射关"), ("T", "花透射还原"),
        ("4", "叶正"), ("9", "叶背"), (".", "叶侧"), ("4", "叶在花逆光下"),
        ("L", "叶专用光"), ("6", "题石在叶专用光下"), ("L", "自然光有朱砂"),
        ("P", "自然光去色"), ("L", "斜光去色"), ("P", "斜光有朱砂"),
        ("5", "立石全貌"), ("P", "立石去色")]):
        at = .4 + i * .3
        p.key(at, key)
        p.mark(at + .17, 201 + i, label)

    m = Track(11.8, True)
    m.mark(.26, 301, "默认环绕")
    m.drag(.35, .10, -.03)
    m.mark(.88, 302, "左拖")
    m.add(1.0, "wheel", 2)
    m.mark(1.25, 303, "滚轮靠近")
    m.add(1.40, "wheel", -2)
    m.mark(1.65, 304, "滚轮退回")
    m.key(1.75, 340, .52)
    m.drag(1.82, -.06, .04)
    m.mark(2.38, 305, "平移")
    m.key(2.5, "V")
    for i, (key, label) in enumerate(zip("WDEQAS", "前右升降左后")):
        t = 2.62 + i * .47
        m.key(t, key, .30)
        m.mark(t + .39, 306 + i, key + label)
    m.key(5.55, "G")
    m.mark(5.86, 312, "落地")
    m.key(5.98, "I")
    m.mark(6.26, 313, "入亭")
    # 进入亭中应允许壶中世界在后台首次预热。把后续输入和写帧分开。
    m.key(8.80, "F")
    m.mark(9.33, 314, "坐观")
    m.key(9.52, "W", .20)
    m.mark(9.92, 315, "起身")
    m.key(10.10, "K")
    m.mark(10.72, 316, "均衡档")
    m.key(10.95, "K")
    m.mark(11.55, 317, "艺术档")

    s = Track(17.0, True)
    s.mark(.25, 401, "春")
    s.key(.44, 295)
    s.mark(4.0, 402, "夏")
    s.key(4.22, 296)
    s.mark(7.78, 403, "秋")
    s.add(7.9, "move", .5, .6)
    s.add(7.95, "button", 1, 1)
    s.gust(8.0, .8, .9, 0)
    s.mark(8.65, 404, "秋风")
    s.add(8.85, "button", 1, 0)
    s.key(9.00, 297)
    s.mark(12.55, 405, "冬")
    s.key(12.72, "B")
    s.mark(14.5, 406, "归春途中")
    s.mark(16.60, 407, "春回开花")

    f = Track(8.3, True)
    for i, n in enumerate([24, 64, 128, 256, 512, 0]):
        t = .45 + i * 1.28
        f.key(t, 292 if n else "1")
        f.mark(t + .97, 501 + i, f"{n} 株" if n else "返回原景")

    return {"bloom": b, "study": p, "camera": m, "seasons": s, "forest": f}


def capture(exe, logs, frames):
    import stone
    runs = {}
    rel = lambda x: Path(os.path.relpath(x, logs)).as_posix()
    meta = dict(schema=1, started_utc=datetime.datetime.now(datetime.timezone.utc).isoformat(),
                executable=exe.name, executable_sha256=sha(exe), platform=platform.system(),
                machine=platform.machine(), python=platform.python_version(), size=SIZE, runs=runs)
    save_json(logs / "capture.json", meta)
    deadline = time.monotonic() + DURATION_LIMIT

    def invoke(name, args, marks=None):
        print("采集", name, flush=True)
        if name != "assets":
            args = ["--hidden", "--silent", "--no-vsync", "--width", str(SIZE[0]),
                    "--height", str(SIZE[1]), "--log", name + ".csv"] + args
        start = time.monotonic()
        r = runs[name] = dict(arguments=args, marks=marks or {})
        try:
            with (logs / (name + ".log")).open("wb") as f:
                result = subprocess.run([str(exe)] + args, cwd=logs, stdout=f, stderr=subprocess.STDOUT,
                                        timeout=max(.01, min(45, deadline - start)), check=False)
                r["returncode"] = result.returncode
        except subprocess.TimeoutExpired:
            r["returncode"] = "timeout"
        r["wall_s"] = round(time.monotonic() - start, 3)
        save_json(logs / "capture.json", meta)
        if r["returncode"] != 0:
            raise RuntimeError(f"{name} 启动或运行失败，请查 {name}.log，返回 {r['returncode']}")

    invoke("assets", ["--verify-assets", "verified.txt"])
    save_json(logs / "stone.json", stone.measure(exe.parent / "assets" / "stone" / "spring.stone"))
    invoke("snapshots", ["--snapshots", rel(frames / "snapshots")])
    for name, track in experiments().items():
        (logs / (name + ".txt")).write_text(track.text(), encoding="utf-8")
        args = ["--clean", "--replay", name + ".txt", "--seconds", str(track.duration),
                "--stills", rel(frames / name)]
        if track.full:
            args.append("--full")
        invoke(name, args, track.marks)
    invoke("journey", ["--case", "journey", "--seconds", "10.5", "--clean",
                       "--capture", rel(frames / "journey.ppm"), "--at", "3.2"])
    invoke("smoke", ["--smoke", "--seconds", "23.5"])
    meta["same_binary_after_run"] = (meta["executable_sha256"] == sha(exe))
    save_json(logs / "capture.json", meta)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--exe", type=Path, help="与 assets 同级的 CGFinalProject")
    p.add_argument("--logs", required=True, type=Path, help="输入轨和报告目录")
    p.add_argument("--frames", required=True, type=Path, help="PPM 与预览目录")
    p.add_argument("--check-only", action="store_true", help="用已有结果重新计算，不启动应用")
    ns = p.parse_args()
    logs, frames = ns.logs.resolve(), ns.frames.resolve()
    if logs == frames or frames in logs.parents or logs in frames.parents:
        p.error("日志、帧请选独立目录，不能互相嵌套")
    if not ns.check_only:
        if not ns.exe or not ns.exe.is_file() or not os.access(ns.exe, os.X_OK):
            p.error("请用 --exe 指定可执行文件")
        for path in (logs, frames):
            if path.exists() and (not path.is_dir() or any(path.iterdir())):
                p.error("采集需空目录，请换新目录或用 --check-only 复算")
        for path in (logs, frames):
            path.mkdir(parents=True, exist_ok=True)
    elif not (logs / "capture.json").is_file() or not frames.is_dir():
        p.error("未找到可复算的 capture.json 或帧目录")
    try:
        if not ns.check_only:
            capture(ns.exe.resolve(), logs, frames)
        import checks
        return checks.analyse(logs, frames)
    except Exception as exc:
        msg = str(exc).replace(str(logs), ".").replace(str(frames), os.path.relpath(frames, logs))
        if ns.exe:
            msg = msg.replace(str(ns.exe.resolve().parent), "<程序目录>")
        save_json(logs / "summary.json", {"passed": False, "error": msg})
        (logs / "summary.md").write_text("# 原作业回归未完成\n\n" + msg + "\n", encoding="utf-8")
        print(msg, file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
