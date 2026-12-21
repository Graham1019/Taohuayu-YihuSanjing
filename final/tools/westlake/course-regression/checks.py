"""Evidence-backed guardrails for the course viewer. No image generation or reference files required."""
import csv
import json
import math
import re
import statistics

from pictures import catalog, difference
from run import experiments, save_json
import report

SEASONS = "spring summer autumn winter".split()
POSE = "eye_x eye_y eye_z dir_x dir_y dir_z fov".split()
SNAPSHOTS = """summer autumn winter lotus lotus-detail summer-path fall-path winter-stairs winter-eave
winter-tea winter-elder winter-grove autumn-rear egrets bell ceiling tea waterline shallows stairs
inside eaves rear elder bay grove landing layout entrance tree bud early wave flower flower-back
flower-edge leaf leaf-back leaf-edge backlight opaque leaf-light stone letters groove aerial litter
flower-bud flower-half stone-unpainted side help prompt""".split()


def read(path):
    return path.read_text(encoding="utf-8", errors="replace")


def numeric(path):
    with path.open(encoding="utf-8-sig", newline="") as f:
        return [{k: float(v) for k, v in row.items() if k != "bookmark"} for row in csv.DictReader(f)]


def xyz(row, prefix="eye_"):
    return tuple(row[prefix + k] for k in "xyz")


def vector(a, b):
    return tuple(y - x for x, y in zip(a, b))


def dot(a, b):
    return sum(x * y for x, y in zip(a, b))


def right(row):
    x, _, z = xyz(row, "dir_")
    h = math.hypot(x, z)
    return -z / h, 0., x / h


def wind(row):
    return row["wind_x"], 0., row["wind_z"]


def equal(a, b, fields):
    return all(abs(float(a[k]) - float(b[k])) < .0001 for k in fields)


def summary(values):
    x = sorted(values)
    return dict(samples=len(x), p50=round(statistics.median(x), 3),
                p95=round(x[math.ceil(.95 * len(x)) - 1], 3), maximum=round(x[-1], 3))


class Evidence:
    def __init__(self, logs, frames):
        self.logs, self.frames = logs, frames
        self.capture = json.loads(read(logs / "capture.json"))
        self.rows, self.events, self.marks = {}, {}, {}
        self.checks, self.metrics, self.warnings = [], {}, []
        self.geometry, self.conditions = {}, {}
        self.groups, self.labels = {}, {}
        self.result = dict(schema=1, executable=self.capture["executable"],
                           executable_sha256=self.capture["executable_sha256"],
                           started_utc=self.capture["started_utc"], checks=self.checks, warnings=self.warnings,
                           metrics=self.metrics, geometry=self.geometry, conditions=self.conditions)

    def test(self, key, label, rule, observed, passed, **data):
        self.checks.append(dict(id=key, title=label, criterion=rule, observed=observed,
                                passed=bool(passed), data=data))

    def diff(self, group, a, b):
        return difference(self.frames / group / (str(a) + ".ppm"), self.frames / group / (str(b) + ".ppm"))

    def read_runs(self):
        runs = self.capture["runs"]
        tracks = experiments()
        expected = ["snapshots", *tracks, "journey", "smoke"]
        errors, driver, revisions = [], [], set()
        for name in expected:
            rows = self.rows[name] = numeric(self.logs / (name + ".csv"))
            events = self.events[name] = read(self.logs / (name + ".csv.events")).splitlines()
            text = read(self.logs / (name + ".log"))
            driver += [name + " " + x for x in text.splitlines()
                       if re.search(r"UNSUPPORTED|unloadable|GL_INVALID|GL_OUT_OF_MEMORY", x, re.I)]
            info = dict(line.split("=", 1) for line in read(self.logs / (name + ".csv.txt")).splitlines() if "=" in line)
            revisions.add(info.get("revision"))
            if name == "snapshots":
                self.conditions.update(info)
                self.conditions["display"] = text.splitlines()[0].split(" | ")[-1]
                line = next(s for s in text.splitlines() if s.startswith("Geometry "))
                self.geometry.update({k: float(v) for k, v in re.findall(r"(\w+)=([0-9.]+)", line)})
            if not (runs[name]["returncode"] == 0 and f"Completed frames={len(rows)} " in text and
                    "GL_errors=0" in text and rows and info["hidden"] == "1" and
                    all(r["index"] == i and r["draws"] > 0 and r["triangles"] > 0 and
                        all(map(math.isfinite, r.values())) for i, r in enumerate(rows))):
                errors.append(name)
            m = self.metrics[name] = {"frames": len(rows), "frame_ms": summary(r["frame_ms"] for r in rows),
                                      "max_rss_mib": round(max(r["rss_mib"] for r in rows), 2)}
            slow = max(rows, key=lambda r: r["frame_ms"])
            if slow["frame_ms"] > 250:
                self.warnings.append(f"{name} 在第 {slow['start_s']:.2f} 秒有 {slow['frame_ms']:.0f} 毫秒长帧，详见对应 CSV。")
            if name not in tracks:
                continue
            track = tracks[name]
            if read(self.logs / (name + ".txt")) != track.text() or runs[name]["marks"] != track.marks:
                errors.append(name + " 输入轨不一致")
            self.groups[name] = []
            marks = m["marks"] = {}
            for label, (at, title) in track.marks.items():
                # The InputTrack delivery condition is elapsed >= cue time. The CSV is rounded to 1e-5 s.
                row = next(r for r in rows if r["start_s"] >= at - .000005)
                marks[label] = dict(title=title, index=int(row["index"]), start_s=row["start_s"])
                self.marks[int(label)] = row
                base = name + "/" + label + ".ppm"
                self.labels[base] = label + " " + title
                self.groups[name].append(base)
                if (sum(f" still {label} world " in line for line in events) != 1 or
                        sum(line.endswith(" mark " + label) for line in events) != 1):
                    errors.append(name + " " + label + " 录像标记缺失")
        rev = self.conditions.get("revision")
        self.test("capture", "日志与可执行文件", "8 组同版本、进程成功、每帧有绘制且 GL 错误为零，输入轨及写帧标记齐全",
                  f"{len(expected)} 组，共 {sum(len(r) for r in self.rows.values()):,} 帧" +
                  ("。异常 " + "、".join(errors) if errors else ""),
                  not errors and self.capture["same_binary_after_run"] and len(revisions) == 1 and rev, errors=errors)
        self.test("driver", "驱动诊断", "无不可载入纹理、GL_INVALID、显存不足或 UNSUPPORTED 报告",
                  f"匹配 {len(driver)} 行", not driver, messages=driver)
        verified = read(self.logs / "verified.txt").splitlines()
        ok = [line for line in verified if line.endswith(" crc32-ok")]
        self.test("assets", "成品资源", "内置校验返回 0，逐项 CRC 通过并含题石及花园着色器",
                  f"{len(ok)} 个文件，{int(self.geometry['trees'])} 株桃树、{int(self.geometry['flowers']):,} 朵花、"
                  f"{int(self.geometry['leaves']):,} 片叶",
                  runs["assets"]["returncode"] == 0 and len(ok) >= 20 and len(ok) == len(verified) - 1 and
                  all(any(x.startswith(name + " ") for x in ok) for name in ["stone/spring.stone", "shaders/garden.frag"]) and
                  self.geometry["flowers"] > 10000 and self.geometry["leaves"] > 4000)

    def gallery(self):
        with (self.frames / "snapshots" / "cameras.csv").open(encoding="utf-8") as f:
            cams = list(csv.DictReader(f))
        self.cams = {r["label"]: r for r in cams}
        self.groups["snapshots"] = ["snapshots/" + name + ".ppm" for name in SNAPSHOTS]
        self.groups["journey"] = ["journey.ppm"]
        self.labels["journey.ppm"] = "跟随离枝花瓣"
        info, sheets = catalog(self.frames, self.groups, self.capture["size"])
        self.result["frames"] = info
        self.result["previews"] = sheets
        invalid = [key for key, row in info.items() if row["levels"] < 40 or row["span"] < 50]
        self.test("pixels", "原始帧", "53 个定机位及全部标记帧为完整的 960×540 P6，每帧抽样至少 40 色阶、跨度 ≥50",
                  f"{len(info)} 张，疑似空白 {len(invalid)} 张",
                  not invalid and len(cams) == len(SNAPSHOTS) and set(self.cams) == set(SNAPSHOTS),
                  invalid=invalid)
        save_json(self.logs / "frame-index.json", dict(frames=info, previews=sheets, labels=self.labels))

    def stone(self):
        detail = json.loads(read(self.logs / "stone.json"))
        g = detail["groups"]
        self.test("stone", "立石几何", "校验和匹配、每条有向边唯一且有反向配对，三个字区覆盖所有凹点，各区有浅中深三档",
                  f"{detail['vertices']:,} 顶点、{detail['triangles']:,} 三角形、{detail['total_cut']:,} 个凹点",
                  detail["checksum_ok"] and detail["edge_pairing_ok"] and len(g) == 3 and
                  sum(v["cut_vertices"] for v in g) == detail["total_cut"] and
                  all(v["peak_mm"] >= 20 and min(v[k] for k in ("shallow_0_5", "medium_5_15", "deep_15_28")) >= 100 for v in g),
                  mesh=detail)
        self.test("depth", "刀槽深度与实面", "每字至少 500 条近邻边的深度差 ≥3 毫米，其中 ≥95% 的真实 z 降幅达到标注差的 70% 至 130%",
                  "，".join(f"{v['glyph']} {v['tested_edges']:,} 条、{100*v['correct_z_fraction']:.2f}%" for v in g),
                  all(v["tested_edges"] >= 500 and v["correct_z_fraction"] >= .95 for v in g))

    def emit(self):
        self.result["passed"] = bool(self.checks) and all(t["passed"] for t in self.checks)
        save_json(self.logs / "summary.json", self.result)
        report.write(self)
        for t in self.checks:
            if not t["passed"]:
                print("未通过", t["id"], t["observed"])
        print(f"{sum(t['passed'] for t in self.checks)}/{len(self.checks)} 项通过，{len(self.warnings)} 条观察。详见日志目录 summary.md")
        return 0 if self.result["passed"] else 1


def flowering(e):
    rows, mk = e.rows["bloom"], e.marks
    before_reset = [r for r in rows if r["start_s"] < 18.04]
    timeline = [mk[n]["bloom_s"] for n in range(101, 105)]
    b_events = sum(s.endswith(" key 66") for s in e.events["bloom"])
    e.test("bloom", "B 开花与重复按键", "先含苞，B 两次，花期连续不倒退，初开、渐开与盛花均到达",
           " → ".join(f"{t:.2f}" if t >= 0 else "含苞" for t in timeline) +
           f" 秒，末花预计 {e.geometry['lastBloom']:.2f} 秒",
           timeline[0] < 0 and 2.8 < timeline[1] < 4 and 5.2 < timeline[2] < 6.4 and
           timeline[3] >= e.geometry["lastBloom"] and b_events == 2 and
           all(a["bloom_s"] <= b["bloom_s"] for a, b in zip(before_reset, before_reset[1:])),
           times=timeline)
    pair = []
    for names, low in [(("bud", "early", "wave", "entrance"), .1),
                       (("flower-bud", "flower-half", "flower"), 5)]:
        for a, b in zip(names, names[1:]):
            cam_a, cam_b = e.cams[a], e.cams[b]
            delta = e.diff("snapshots", a, b)
            keys = {k for k in cam_a if cam_a[k] != cam_b[k]}
            pair.append(dict(old=a, new=b, threshold=low, **delta, isolated=(
                keys == {"bloom_s", "label"} and float(cam_a["bloom_s"]) < float(cam_b["bloom_s"]))))
    e.test("progress", "同机位逐段开放", "仅花期变化，全景相邻阶段变化像素 >0.1%，花苞、半开、全开近景相邻阶段 >5%",
           "全景 " + "、".join(f"{d['changed_pct']:.2f}%" for d in pair[:3]) +
           "，近景 " + "、".join(f"{d['changed_pct']:.2f}%" for d in pair[3:]),
           all(d["isolated"] and d["changed_pct"] > d["threshold"] for d in pair), comparisons=pair)
    e.test("reset", "R 重播", "强风后花期回到首秒，风与动态瓣计数清零，2 号镜头保留",
           f"花期 {mk[111]['bloom_s']:.2f} 秒，已离枝 {mk[111]['released']:.0f} 片",
           0 < mk[111]["bloom_s"] < 1 and
           all(mk[111][k] == 0 for k in "released flying floating grounded splashes wind_x wind_z".split()) and
           equal(mk[110], mk[111], POSE))


def gestures(e):
    mk, rows = e.marks, e.rows["bloom"]
    direction = right(mk[105])
    toward = (direction[2], 0., -direction[0])
    projected = []
    for j, axis in enumerate([direction, direction, direction, toward]):
        lo = 12.15 + j
        samples = [dot(wind(r), axis) for r in rows if lo <= r["start_s"] < lo + .44]
        projected.append(round(statistics.median(samples), 3))
    slow, quick, back, forward = projected
    peak = max(math.hypot(*wind(r)) for r in rows)
    tail = math.hypot(*wind(mk[110]))
    evs = e.events["bloom"]
    e.test("wind", "右键速度及方向", "慢右拖投影 0.5 至 3，快拖 >5 且超过慢拖两倍，反拖 <−5，前吹 >5，全程风速 ≤9.01 米/秒",
           "慢、快、反、前 " + " / ".join(f"{x:.2f}" for x in projected) + " 米/秒",
           .5 < slow < 3 and quick > max(5, slow * 2) and back < -5 and forward > 5 and peak <= 9.01,
           projected_m_s=projected, peak_m_s=round(peak, 3))
    e.test("wind-lock", "右键优先与衰减", "取得并释放指针各一次，中途左键不夺视角，松手约 2 秒后风速 <0.3 米/秒",
           f"余风 {tail:.3f} 米/秒，视角位移 {math.dist(xyz(mk[105]), xyz(mk[110])):.4f} 米",
           tail < .3 and all(sum(line.endswith(s) for line in evs) == 1 for s in (" wind capture", " wind release")) and
           all(equal(r, mk[105], POSE) for r in rows if 11.5 <= r["start_s"] < 18))
    counts = [int(mk[i]["released"]) for i in (105, 106, 107, 108, 109, 110)]
    mild = counts[1] - counts[0]
    fast = counts[2] - counts[1]
    e.test("release", "风速影响落瓣", "相邻约 1 秒内快拖新增瓣 >20 且 >慢拖 2 倍，强风后同时有飞行、落地、漂浮和入水事件",
           f"慢拖新增 {mild} 片，快拖新增 {fast} 片，最终累计 {counts[-1]} 片，入水 {mk[110]['splashes']:.0f} 次",
           fast > max(20, 2 * mild) and all(mk[110][k] > 0 for k in ("flying", "grounded", "floating", "splashes")) and
           all(a < b for a, b in zip(counts, counts[1:])), counts=counts)
    count = 0
    cap = int(e.geometry["particleCapacity"])
    pool_max = 0
    for group in (rows, e.rows["journey"]):
        for r in group:
            active = r["flying"] + r["floating"] + r["grounded"]
            pool_max = max(pool_max, int(active))
            count += int(active + r["recycled"] != r["released"] or active > cap)
    e.test("budget", "动态瓣守恒", "开花送风和单瓣跟踪每帧满足累计释放等于飞行、落地、漂浮和已回收之和，未超池容量",
           f"不符 {count} 帧，活跃峰值 {pool_max:,} / {cap:,}", count == 0)


def journey(e):
    trace = numeric(e.logs / "journey.csv.tracking.csv")
    if not trace:
        e.test("source", "单瓣来源", "单瓣跟踪日志非空", "未捕获源花瓣", False)
        return
    first = trace[0]
    part = int(first["part"])
    ident = ("id", "flower", "part", "released_s", "source_x", "source_y", "source_z")
    offset = math.dist(xyz(first, ""), xyz(first, "source_"))
    age = first["sim_s"] - first["released_s"]
    dist = max(math.dist(xyz(r, ""), xyz(first, "source_")) for r in trace)
    qerr = max(abs(math.hypot(*(r[k] for k in ("qx", "qy", "qz", "qw"))) - 1) for r in trace)
    source = (first["id"] > 0 and first["flower"] == e.geometry["macro"] and 0 <= part <= 4 and
              all(equal(r, first, ident) and int(r["mask"]) & (1 << part) for r in trace))
    e.test("source", "离枝和原花缺瓣", "同一微距花、瓣号与粒子 ID 持续，掩码对应位始终置位，首帧距释放 ≤0.12 秒、距锚点 <0.20 米",
           f"源花 {first['flower']:.0f}，瓣号 {part}，粒子 {first['id']:.0f}，掩码 {int(first['mask']):05b}，"
           f"首帧偏移 {offset*1000:.2f} 毫米，连续 {len(trace):,} 帧",
           source and len(trace) > 30 and -.001 <= age <= .12 and offset < .20,
           source_id=int(first["id"]), flower=int(first["flower"]), part=part, age_s=round(age, 5),
           first_position_error_m=round(offset, 6), frames=len(trace))
    wet = [r for r in trace if r["water_age_s"] >= 0]
    impact = sum(int(r["splashes_this_frame"]) for r in trace)
    error = max((abs(r["water_delta_m"]) for r in wet), default=0)
    wet_sec = max((r["water_age_s"] for r in wet), default=0.)
    e.test("flight", "同一片花瓣的轨迹", "离源 >1 米，姿态四元数长度误差 <0.002，入水一次，漂浮 ≥0.25 秒且质心距水面 <5 厘米",
           f"最远 {dist:.2f} 米，入水 {impact} 次，漂浮 {wet_sec:.2f} 秒，距水面峰值 {error*1000:.1f} 毫米",
           dist > 1 and qerr < .002 and impact == 1 and wet_sec >= .25 and error < .05 and
           all(a["sim_s"] <= b["sim_s"] for a, b in zip(trace, trace[1:])),
           max_quaternion_length_error=qerr, floating_samples=len(wet), max_water_distance_m=round(error, 6))


def materials(e):
    from pictures import centre_stats
    mk = e.marks
    poses = [mk[i] for i in range(201, 221)]
    lights = [int(r["inspection_light"]) for r in poses]
    freeze_fields = ["sim_s", "bloom_s", "spring", "summer", "autumn", "winter"]
    e.test("pause", "暂停检查与 L 光照", "20 个标记处相同模拟时间和花期，光源按 0→1→2→3→0→1 轮换",
           f"模拟时间 {mk[201]['sim_s']:.3f} 秒，花期 {mk[201]['bloom_s']:.3f} 秒，光照档 {sorted(set(lights))}",
           all(r["paused"] and equal(r, poses[0], freeze_fields) for r in poses) and
           lights == [0]*4 + [1] + [2]*7 + [3]*2 + [0]*2 + [1]*4)
    for first, name, label in [(201, "flower", "花"), (209, "leaf", "叶")]:
        front, rear, side = [mk[i] for i in range(first, first + 3)]
        a = dot(xyz(front, "dir_"), xyz(rear, "dir_"))
        b = dot(xyz(front, "dir_"), xyz(side, "dir_"))
        change = e.diff("study", first, first + 1)
        e.test(name, label + "正反与侧面", "正背视线点积 <−0.8，正侧点积绝对值 <0.6，正背变化像素 >30%，光照档相同",
               f"正背 {a:.3f}，正侧 {b:.3f}，变化 {change['changed_pct']:.1f}%",
               a < -.8 and abs(b) < .6 and change["changed_pct"] > 30 and
               front["inspection_light"] == rear["inspection_light"] == side["inspection_light"],
               frames=[first, first + 1, first + 2], change=change)
    comparisons = []
    for a, b, field, threshold in [(206, 207, "transmission", 10), (212, 213, "inspection_light", 10),
                                   (215, 216, "pigment", 10), (216, 217, "inspection_light", 10),
                                   (217, 218, "pigment", 10), (219, 220, "pigment", 5)]:
        fields = POSE + freeze_fields + ["transmission", "pigment", "inspection_light", "msaa", "shadow_size"]
        fields.remove(field)
        delta = e.diff("study", a, b)
        ok = equal(mk[a], mk[b], fields) and mk[a][field] != mk[b][field] and delta["changed_pct"] > threshold
        comparisons.append(dict(a=a, b=b, factor=field, changed_pct_min=threshold, passed=ok, **delta))
    e.test("toggle", "T、L、P 输入回放", "固定镜头、花期和时钟，仅切一项，变化像素 >10%，整石 >5%",
           "，".join(f"{p['a']}→{p['b']} {p['changed_pct']:.1f}%" for p in comparisons),
           all(p["passed"] for p in comparisons), comparisons=comparisons)
    pairs = []
    for a, b, field in [("backlight", "opaque", "transmission"), ("letters", "groove", "pigment")]:
        x, y = e.cams[a], e.cams[b]
        changed = {k for k in x if x[k] != y[k]}
        pairs.append(dict(a=a, b=b, isolated=changed == {field, "label"} and x[field] == "1" and y[field] == "0",
                          **e.diff("snapshots", a, b)))
    e.test("fixed", "独立定时对照", "同机位相机表除标签和透射或颜料字段外完全相同，各组变化像素 >10%",
           f"花瓣 {pairs[0]['changed_pct']:.2f}%，题石 {pairs[1]['changed_pct']:.2f}%",
           all(p["isolated"] and p["changed_pct"] > 10 for p in pairs), pairs=pairs)
    regions = {i: centre_stats(e.frames / "study" / (str(i) + ".ppm")) for i in [206, 207, 208, 215, 216, 217, 218]}
    return_diff = e.diff("study", 206, 208)
    lift = regions[206]["rgb_mean"] - regions[207]["rgb_mean"]
    e.test("transmission", "逆光花瓣明暗", "T 切换开→关→开，中央 RGB 均值下降 >20/255，还原帧变化 <0.1%",
           f"关闭后下降 {lift:.2f}，还原差 {return_diff['changed_pct']:.3f}%",
           [int(mk[i]["transmission"]) for i in [206, 207, 208]] == [1, 0, 1] and
           lift > 20 and return_diff["changed_pct"] < .1, roi={i: regions[i] for i in [206, 207, 208]})
    red = [regions[i]["red_pct"] for i in [215, 216, 217, 218]]
    contrast = regions[217]["p95_minus_p05"]
    e.test("pigment", "朱砂与去色后刻槽", "中央红色占比着色 >5%、去色 <1%，侧光去色后 95 与 5 分位亮度差 >40/255",
           "红色 " + " / ".join(f"{r:.1f}%" for r in red) + f"，去色侧光亮度差 {contrast:.1f}",
           red[0] > 5 and red[1] < 1 and red[2] < 1 and red[3] > 5 and contrast > 40,
           roi={i: regions[i] for i in [215, 216, 217, 218]})


def camera(e):
    mk = e.marks
    moved = lambda i, j: math.dist(xyz(mk[i]), xyz(mk[j]))
    alignment = dot(xyz(mk[301], "dir_"), xyz(mk[302], "dir_"))
    zoom = dot(vector(xyz(mk[302]), xyz(mk[303])), xyz(mk[302], "dir_"))
    settle, pan = moved(302, 304), moved(304, 305)
    e.test("mouse", "左拖、滚轮与 Shift 平移", "环绕左拖转向点积 <0.99，滚轮沿前方移动 >1 米，反滚误差 <0.1 米，平移 >0.2 米且方向不变",
           f"点积 {alignment:.3f}，靠近 {zoom:.2f} 米，复位差 {settle:.4f} 米，平移 {pan:.2f} 米",
           all(mk[i]["camera_mode"] == 1 for i in range(301, 306)) and alignment < .99 and zoom > 1 and
           settle < .1 and pan > .2 and equal(mk[304], mk[305], ["dir_x", "dir_y", "dir_z"]) and
           all(r["world"] == 0 and r["passage"] == 0 for r in e.rows["camera"]))
    axes = [xyz(mk[305], "dir_"), right(mk[305]), (0., 1., 0.)]
    axes.extend(tuple(-v for v in axis) for axis in axes[::-1])
    distances = [round(dot(vector(xyz(mk[i - 1]), xyz(mk[i])), axis), 3) for i, axis in enumerate(axes, 306)]
    e.test("keys", "W D E Q A S 六向飞行", "每键在对应方向位移 >0.3 米，均属自由飞行",
           " / ".join(f"{n:.2f}" for n in distances) + " 米", min(distances) > .3 and
           all(mk[i]["camera_mode"] == 0 for i in range(306, 312)), projected_m=distances)
    modes = [int(mk[i]["camera_mode"]) for i in [312, 313, 314, 315]]
    descent = mk[313]["eye_y"] - mk[314]["eye_y"]
    e.test("walk", "落地、入亭与坐观", "G 和 I 转为步行，F 落座下降 >0.2 米，W 起身回步行",
           f"模式 {modes}，下降 {descent:.2f} 米", modes == [2, 2, 3, 2] and descent > .2)
    sizes = [int(mk[i]["shadow_size"]) for i in [315, 316, 317]]
    e.test("quality", "K 画质往返", "均衡档阴影尺寸减小，恢复艺术档后阴影尺寸与采样数一致",
           f"阴影贴图边长 {sizes}", sizes[0] == sizes[2] > sizes[1] and mk[315]["msaa"] == mk[317]["msaa"])


def seasons(e):
    mk, rows = e.marks, e.rows["seasons"]
    delta = max(abs(sum(r[k] for k in SEASONS) - 1) for r in rows)
    peak = max(abs(a[k] - b[k]) for a, b in zip(rows, rows[1:]) for k in SEASONS)
    times = [401, 402, 403, 405]
    changed = [e.diff("seasons", a, b)["changed_pct"] for a, b in zip(times, times[1:])]
    e.test("seasons", "原景四季", "四季依次达到权重 1，权重和误差 <0.001，逐帧变化 <0.1，同镜头相邻季节画面变化 >20%",
           "春夏、夏秋、秋冬变化 " + " / ".join(f"{d:.1f}%" for d in changed) + f"，最大权重步长 {peak:.4f}",
           all(mk[i][s] > .999 and equal(mk[i], mk[401], POSE) for i, s in zip(times, SEASONS)) and
           delta < .001 and peak < .1 and min(changed) > 20, max_weight_error=delta)
    a, w = mk[404], mk[405]
    e.test("autumn", "秋叶、冬雪与右拖", "秋季有飘叶和地面叶，右拖风速 >5 米/秒，冬季无飘叶且有雪，纯秋阶段不再释放春瓣",
           f"秋风 {math.hypot(*wind(a)):.2f} 米/秒，飘叶 {a['falling_leaves']:.0f}，地面叶 {a['floor_leaves']:.0f}，冬雪 {w['flakes']:.0f}",
           mk[403]["falling_leaves"] > 0 and a["falling_leaves"] > 0 and a["floor_leaves"] > 0 and
           a["autumn"] > .999 and math.hypot(*wind(a)) > 5 and w["falling_leaves"] == 0 and
           a["released"] == mk[403]["released"] and w["flakes"] > 0)
    q, r = mk[406], mk[407]
    e.test("queued", "冬季按 B", "归春途中等待开花，回春后解除等待且花期从首秒启动",
           f"归春中春季占 {q['spring']*100:.1f}%，到春后花期 {r['bloom_s']:.2f} 秒",
           q["queued_bloom"] == 1 and q["bloom_s"] < 0 and 0 < q["spring"] < 1 and r["spring"] > .999 and
           not r["queued_bloom"] and 0 < r["bloom_s"] < 1.5 and
           all(any(s.endswith(" bloom " + event) for s in e.events["seasons"]) for event in ["queued", "resumed"]))


def forest(e):
    mk = e.marks
    bands = []
    for i, count in enumerate([24, 64, 128, 256, 512]):
        r = mk[501 + i]
        # Trim the first 0.28 s of switching and stop before the next key. Include still readback cost.
        start = .45 + i * 1.28 + .28
        times = [v["frame_ms"] for v in e.rows["forest"] if start <= v["start_s"] < start + .95
                 and v["trees"] == count and v["world"] == 2]
        bands.append(dict(trees=int(r["trees"]), shown=int(r["main_visible"]), expected=count,
                          main_triangles=int(r["main_triangles"]), ms=summary(times) if times else {}))
    e.result["forest_samples"] = bands
    trees = [int(mk[i]["trees"]) for i in range(501, 507)]
    e.test("forest", "F3 林场与 1 返回", "5 档树量与主视图可见数一致，每档至少 3 帧，主视图三角形递增，1 返回八株原景",
           " → ".join(map(str, trees)) + " 株",
           all(b["trees"] == b["shown"] == b["expected"] and b["ms"].get("samples", 0) >= 3 for b in bands) and
           all(a["main_triangles"] < b["main_triangles"] for a, b in zip(bands, bands[1:])) and
           mk[506]["world"] == 0 and trees[-1] == 8 and equal(mk[401], mk[506], POSE))
    def levels(r, obj):
        return [int(r["main_" + obj + str(i)]) for i in range(3)]
    near, wide = levels(mk[105], "tree"), levels(mk[104], "tree")
    e.test("lod", "远近细节层级", "2 号近景出现近档树、叶和花，全景以远档树为主，镜像与阴影都有绘制",
           f"近中远三档树数，近景 {near}，全景 {wide}",
           near[0] > 0 and wide[2] > wide[0] and all(levels(mk[105], k)[0] > 0 for k in ["flower", "leaf"]) and
           mk[104]["mirror_draws"] > 0 and mk[104]["shadow_draws"] > 0)


def smoke(e):
    events = e.events["smoke"]
    rows = e.rows["smoke"]
    sizes = sorted(set((int(r["width"]), int(r["height"])) for r in rows))
    required = ["wheel displacement verified", "framebuffer ", "key 294", "solid blocked tap", "tap ",
                "tour start", "tour takeover", "winter frozen"]
    missing = [token for token in required if not any(s.split(" ", 1)[1].startswith(token) for s in events)]
    e.test("smoke", "补充自检", "23.5 秒内置自检正常退出，有缩放、滚轮、F5、遮挡、点水、导览接管与冬季暂停记录",
           "帧缓冲 " + "、".join(f"{w}×{h}" for w, h in sizes) +
           ("，缺少 " + "、".join(missing) if missing else "，关键事件齐全"),
           len(sizes) >= 2 and not missing and rows[-1]["start_s"] > 23 and
           e.capture["runs"]["smoke"]["returncode"] == 0, missing=missing)


def analyse(logs, frames):
    e = Evidence(logs, frames)
    e.read_runs()
    e.gallery()
    e.stone()
    for method in [flowering, gestures, journey, materials, camera, seasons, forest, smoke]:
        method(e)
    return e.emit()
