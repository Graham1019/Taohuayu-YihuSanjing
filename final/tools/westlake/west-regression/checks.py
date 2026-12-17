"""Interpret the unmodified application's telemetry. No source or network access."""
from bisect import bisect_right
from collections import Counter
import json
import math
from pathlib import Path
import re
import statistics

from evidence import (AXES, CLOCK, COVER, LAKE, LIGHT, POSE,
                      compare, png_rgb, ppm_rgb, profile_errors, read, rows_of, state_diff)
from route import TRIPS, itinerary

WORLDS = ["islet", "grove", "stress", "westlake"]
NAMES = ["桃花屿", "桃花林", "林场", "西湖"]


def one(events, prefix):
    hits = [t for t, text in events if text.startswith(prefix)]
    if len(hits) != 1:
        raise ValueError(f"事件 {prefix} 应恰好出现一次，实际出现 {len(hits)} 次")
    return hits[0]


def environment(path):
    return dict(line.split("=", 1) for line in read(path).splitlines() if "=" in line)


def median(items):
    return round(statistics.median(items), 4)


class Audit:
    def __init__(self, logs, frames):
        self.logs, self.frames = logs, frames
        self.meta = json.loads(read(logs / "capture.json"))
        self.route = itinerary()
        self.cfg = environment(logs / "visit.csv.txt")
        self.rows = list(rows_of(logs / "visit.csv"))
        raw = [s.split(" ", 1) for s in read(logs / "visit.csv.events").splitlines()]
        first = one([(float(t), msg) for t, msg in raw], "first loop")
        self.events = [(float(t) - first, msg) for t, msg in raw]
        self.marks, self.photos, self.tests, self.notes = {}, {}, [], []
        self.result = dict(schema=1, started_utc=self.meta["started_utc"], executable=self.meta["executable"],
                           sha256=self.meta["sha256"], environment=self.cfg, checks=self.tests, observations=self.notes)
        self.result["frames"] = len(self.rows)

    def check(self, key, name, criterion, observed, ok, **details):
        self.tests.append(dict(id=key, title=name, criterion=criterion, observed=observed,
                               passed=bool(ok), details=details))

    def base(self):
        logs, rows, events, cfg, route = self.logs, self.rows, self.events, self.cfg, self.route
        meta = self.meta
        runs = meta["runs"]
        bad = []
        for r in runs:
            name = r["name"]
            info = environment(logs / (name + ".csv.txt"))
            log = read(logs / (name + ".log"))
            n = len(rows) if name == "visit" else 1
            if (r["exit"] != 0 or f"Completed frames={n} " not in log or "GL_errors=0" not in log or
                    re.search(r"UNSUPPORTED|unloadable|GL_INVALID|GL_OUT_OF_MEMORY|failed", log, re.I) or
                    info["hidden"] != "1" or info["vsync_requested"] != "0" or
                    info["revision"] != cfg["revision"] or info["framebuffer"] != "1920x1080" or
                    int(info["profile_restored"]) != int(name != "visit")):
                bad.append(name)
        clean_rows = all(i == r["index"] and (r["width"], r["height"]) == (1920, 1080)
                         and r["draws"] > 0 and r["triangles"] > 0 and
                         all(math.isfinite(v) for k, v in r.items() if k != "bookmark") for i, r in enumerate(rows))
        self.check("run", "采集与复拍环境", "同一可执行文件，1920×1080 隐藏窗口、无垂直同步，各进程正常退出且 GL 零错误",
                   f"{len(rows):,} 帧，{len(runs) - 1} 次复拍，运行异常 {len(bad)} 组",
                   len(runs) == 1 + len(route.photos) and not bad and clean_rows and meta["same_binary"],
                   errors=bad)
        times = [r["start_s"] for r in rows]
        off = []
        for key in route.marks:
            n = int(key)
            t = next(
                t for t, message in events if message == f"mark {n}")
            # The event is recorded just after polling, before this frame is simulated and drawn.
            i = bisect_right(times, t + .000005) - 1
            row = self.marks[n] = rows[i]
            world = WORLDS[int(row["world"])]
            still = f"still {n} world {world} "
            if (i < 0 or abs(row["start_s"] - t) > .1 or row["passage"] or
                    sum(s == f"mark {n}" for _, s in events) != 1 or
                    sum(s.startswith(still) for _, s in events) != 1):
                off.append(n)
            data = ppm_rgb(self.frames / "stills" / (key + ".ppm"))
            if len(set(data[::101])) < 50:
                off.append(n)
        self.result["landmarks"] = {key: {k: row[k] for k in ["index", "start_s", "world", "epoch", "paused",
            "bookmark", "mesh_vaos", "crown_blocks", "queued_bloom", "rss_mib"] + LAKE} for key, row in self.marks.items()}
        self.check("marks", "事件与画面配对", "各标记只有一次对应写帧，场景与逐帧记录匹配，P6 文件完整且色阶抽样 ≥50",
                   f"{len(self.marks)} 个标记，异常 {off or '无'}", not off and
                   meta["marks"] == route.marks and meta["photos"] == route.photos and
                   read(logs / "visit.txt") == route.text() and
                   meta["transitions"] == route.transitions and one(events, "key 256") > times[-1] - .1)
        peak = max(rows, key=lambda r: r["frame_ms"])
        if peak["frame_ms"] > 250:
            self.notes.append(f"主进程第 {peak['start_s']:.3f} 秒出现 {peak['frame_ms']:.1f} 毫秒帧，包含取证开销。")
        self.result["visit_peak_ms"] = peak["frame_ms"]

    def portals(self):
        events, rows, destinations = self.events, self.rows, self.route.transitions
        passages = self.result["passages"] = []
        source = "islet"
        invalid = []
        for n, dest in enumerate(destinations, 1):
            prefix = f"passage {n} "
            accept = one(events, prefix + "accepted from " + source)
            response = one(events, prefix + "first response swap")
            commit = one(events, prefix + "commit_ms ")
            target = one(events, prefix + "first target swap")
            settled = one(events, prefix + "settled")
            part = [r for r in rows if r["passage"] == n]
            switch = next(i for i, r in enumerate(part) if r["world"] == WORLDS.index(dest))
            before, after = part[:switch], part[switch:]
            passes = (accept <= response <= commit <= target <= settled and
                      all(r["world"] == WORLDS.index(source) for r in before) and
                      all(r["world"] == WORLDS.index(dest) for r in after) and
                      all(r["paused"] == 1 for r in part) and
                      all(len(set(r["sim_s"] for r in side)) == 1 for side in [before, after]) and
                      before[-1]["epoch"] + 1 == after[0]["epoch"] and
                      before[-1]["passage_time"] >= .76 and after[0]["passage_time"] == .91 and
                      part[0]["passage_time"] == 0 and part[-1]["passage_time"] >= 1.95 and
                      all(x["passage_time"] <= y["passage_time"] for x, y in zip(part, part[1:])))
            if not passes:
                invalid.append(n)
            passages.append(dict(serial=n, source=source, dest=dest, accepted_s=round(accept, 6),
                                 response_ms=round(1000*(response - accept), 3),
                                 first_target_ms=round(1000*(target - accept), 3),
                                 commit_s=round(commit, 6), settled_s=round(settled, 6),
                                 incoming_epoch=int(after[0]["epoch"]), samples=len(part), passed=passes))
            source = dest
        ids = [int(t.split()[2]) for _, t in events if t.startswith("press hit ")]
        activations = [t.split()[1] for _, t in events if t.startswith("activate ")]
        expected = destinations[:3] + ["stress", "westlake"] + destinations[3:]
        self.check("route", "同进程场景路线", "桃花屿→林→屿→湖→林场→湖，五轮回屿再入湖，最后点湖中茶壶回屿",
                   f"{len(activations)} 次激活，石碑命中 {ids.count(1)} 次，茶壶命中 {ids.count(4)} 次",
                   activations == expected and ids[:3] == [1, 1, 4] and ids.count(4) == TRIPS + 2 and
                   ids[-1] == 4 and not any("failed" in msg for _, msg in events), activations=activations, hits=ids)
        self.check("gates", "逐次切换", "每次均有受理、首次响应、切换、目标首帧与完成。遮蔽后只交接一次，目标首帧过渡时间为 0.91 秒，暂停时两端时钟各自固定",
                   f"{len(passages)} 次单程切换，异常序号 {invalid or '无'}",
                   not invalid and max(r["passage"] for r in rows) == len(passages))
        cold = passages[2]
        prep = one(events, "preparing westlake")
        cpu = one(events, "westlake cpu ready ")
        warm = one(events, "westlake warm ")
        loaded = one(events, "prepare westlake cpu_ms ")
        lead_ms = round(1000 * (warm - cold["accepted_s"]), 3)
        timing = self.result["cold"] = dict(preparation_s=round(prep, 6), cpu_ms=round((cpu-prep)*1000, 3),
                                            warm_ms=round((warm-prep)*1000, 3), accepted_before_warm_ms=lead_ms)
        self.check("cold", "首次点壶入湖", "本进程首次加载西湖，点壶在准备完成前被受理，目标就绪后才激活。整轮只加载一次",
                   f"准备 {timing['warm_ms']:.1f} 毫秒，提前 {lead_ms:.1f} 毫秒受理，首次响应 {cold['response_ms']:.1f} 毫秒",
                   prep <= cpu <= loaded <= warm <= cold["commit_s"] and prep <= cold["accepted_s"] < warm and
                   self.marks[105]["bookmark"] == "tea" and self.marks[105]["autumn"] == 1)

    def between(self, left, right):
        return self.rows[int(self.marks[left]["index"]):int(self.marks[right]["index"]) + 1]

    def visit(self):
        m = self.marks
        island = [r for r in self.between(104, 117) if r["world"] == 0]
        local = POSE + CLOCK + ["queued_bloom", "paused", "trees", "pigment", "transmission"]
        differences = Counter(k for r in island for k in state_diff(m[104], r, local))
        self.check("island", "桃花屿独立进度", "入林前后镜头、花期和季节不变。切到茶壶后每次回屿仍保持同一视角和待开花状态",
                   f"桃花屿时钟 {m[104]['sim_s']:.5f} 秒，返屿相关 {len(island):,} 帧，差异字段 {len(differences)} 项",
                   not state_diff(m[101], m[103], local) and m[101]["queued_bloom"] == m[104]["queued_bloom"] == 1 and
                   m[102]["camera_mode"] == 2 and m[102]["world"] == 1 and m[104]["paused"] and
                   not differences and m[117]["world"] == 0, differences=dict(differences))
        panel = [int(s.split()[1]) for _, s in self.events if s.startswith("panel ")]
        expected = [1, 31, 41, 52, 63, 13, 43, 53, 6] + [1, 9] * TRIPS + [6, 10]
        targets = ["travel quyuan", "weather 1", "hour 2", "phenology 3", "weather 3", "hour 3", "travel tea"]
        self.check("menu", "鼠标点选与环境目标", "初访点开面板，选曲院风荷、雨、星夜、冬，面板恢复后选雪和晨曦，再点击上船。暂停时只改目标",
                   f"面板动作 {len(panel)} 次，暂停中站点 {m[106]['bookmark']}，时钟 {m[106]['sim_s']:.3f} 秒",
                   panel == expected and all(s in [msg for _, msg in self.events] for s in targets) and
                   m[106]["bookmark"] == "quyuan" and m[106]["weather"] == 1 and m[106]["hour"] == 2 and
                   m[106]["paused"] == 1 and not state_diff(m[105], m[106], ["sim_s", "wetness", "snowpack"] + AXES + LIGHT + COVER),
                   panel=panel)
        rain, mix, snow = m[107], m[108], m[109]
        lake = [r for r in self.rows if r["world"] == 3]
        err = max(abs(sum(r[k] for k in fields) - 1) for r in lake for fields in [AXES, COVER, LIGHT])
        self.check("weather", "雨夜到雪晨", "冬夜雨权重与夜权重 >0.9，转场时雨、雪、夜、晨各占部分权重，最后雪与晨 >0.9。三组权重和误差 <0.001",
                   f"雨夜 {rain['cover_rain']:.3f}/{rain['light_night']:.3f}，交替时雨雪 {mix['cover_rain']:.3f}/"
                   f"{mix['cover_snow']:.3f}，雪晨 {snow['cover_snow']:.3f}/{snow['light_dawn']:.3f}",
                   min(rain["winter"], rain["cover_rain"], rain["light_night"]) > .9 and
                   all(.01 < mix[k] < .99 for k in ["cover_rain", "cover_snow", "light_night", "light_dawn"]) and
                   min(snow["winter"], snow["cover_snow"], snow["light_dawn"]) > .9 and err < .001,
                   max_weight_error=err)
        self.check("surface", "湿度和积雪", "先由干燥转湿，随后有雪且积雪继续增加，所有帧两值均在 0 至 1 内",
                   f"湿度 {m[105]['wetness']:.3f} → {rain['wetness']:.3f} → {snow['wetness']:.3f}，"
                   f"雪量 {rain['snowpack']:.3f} → {mix['snowpack']:.3f} → {snow['snowpack']:.3f}",
                   m[105]["wetness"] == 0 and rain["wetness"] > .5 and snow["wetness"] > .5 and
                   rain["snowpack"] == 0 < mix["snowpack"] < snow["snowpack"] and snow["snowpack"] > .3 and
                   all(0 <= r[k] <= 1.00001 for r in lake for k in ["wetness", "snowpack"]))

    def boat(self):
        m = self.marks
        a, b, resumed = m[1081], m[109], m[115]
        force = lambda r: math.hypot(r["wind_x"], r["wind_z"])
        eye = lambda r: [r["eye_" + k] for k in "xyz"]
        motion = math.dist(eye(m[114]), eye(resumed))
        angle = sum(a["dir_" + k] * b["dir_" + k] for k in "xyz")
        fixed = [k for k in LAKE if k not in ("dir_x", "dir_y", "dir_z", "fov")]
        self.check("camera", "带风暂停后转镜和变焦", "阵风 >3 米/秒，左拖前后视线点积 <0.99，滚轮缩窄视角，船位、眼位、时钟、天气与风保持不动",
                   f"风 {force(b):.2f} 米/秒，视线点积 {angle:.3f}，视角 {a['fov']:.2f}° → {b['fov']:.2f}°",
                   b["aboard"] == b["paused"] == a["paused"] == 1 and force(a) > 3 and
                   angle < .99 and b["fov"] < a["fov"] - 2 and not state_diff(a, b, fixed) and
                   all(any(s.startswith(k) for _, s in self.events) for k in ["wind capture", "wind release", "wheel 2"]))
        self.check("stress", "舟上 F3、1", "进入 24 株林场，1 返回西湖并保持暂停，镜头、手势风、船速、时钟与环境状态完全匹配",
                   f"{int(m[110]['trees'])} 株，回到 {m[111]['bookmark']}，航程 {m[111]['boat_m']:.3f} 米",
                   m[110]["world"] == 2 and m[110]["trees"] == 24 and m[111]["world"] == 3 and
                   m[111]["paused"] == 1 and m[111]["bookmark"] == "boat" and not state_diff(b, m[111]))
        parked = [r for r in self.between(109, 114) if r["world"] == 3]
        differences = Counter(k for r in parked for k in state_diff(b, r, LAKE + ["paused", "bookmark"]))
        self.check("parking", "五轮回访保留舟与环境", "含过渡在内所有西湖帧的书签、相机、时钟、船、风、天气、光照与湿雪字段均不变",
                   f"检查 {len(parked):,} 帧，航程 {b['boat_m']:.3f} 米，时钟 {b['sim_s']:.5f} 秒，差异字段 {len(differences)} 项",
                   b["boat_m"] > 1 and b["vessel_m_s"] > 0 and not differences and
                   len(set(r["epoch"] for r in parked)) == TRIPS + 2, differences=dict(differences))
        dt = resumed["sim_s"] - b["sim_s"]
        dx = resumed["boat_m"] - b["boat_m"]
        self.check("resume", "恢复后续航", "恢复后时间前进 1 至 2.5 秒，航程和视点均前进 >1 米，阵风衰减，雪量继续增加",
                   f"时间 +{dt:.3f} 秒，航程 +{dx:.3f} 米，眼位移动 {motion:.3f} 米，余风 {force(resumed):.3f} 米/秒",
                   resumed["aboard"] and not resumed["paused"] and 1 < dt < 2.5 and dx > 1 and motion > 1 and
                   force(resumed) < .5 and resumed["snowpack"] > b["snowpack"])
        self.check("land", "离船、茶席和返屿", "G 就近上岸进入步行，Home 回茶席后实际点击壶身，返屿保持暂停",
                   f"步行书签 {m[1151]['bookmark']}，茶席书签 {m[116]['bookmark']}，最终场景 {NAMES[int(m[117]['world'])]}",
                   m[1151]["camera_mode"] == 2 and not m[1151]["aboard"] and m[1151]["bookmark"].startswith("landing")
                   and m[116]["bookmark"] == "tea" and m[117]["world"] == 0 and m[117]["paused"])

    def inventory(self):
        # Compare visits to the same camera, after the first use of the temporary F3 range.
        # Different cameras can populate new VAOs, and an island has its own tree blocks.
        stable = [r for r in self.between(111, 114) if r["passage"] == 0]
        samples = self.result["inventory"] = []
        for epoch in sorted(set(int(r["epoch"]) for r in stable)):
            q = [r for r in stable if r["epoch"] == epoch]
            samples.append(dict(epoch=epoch, world=WORLDS[int(q[0]["world"])], frames=len(q),
                                rss_mib=median(r["rss_mib"] for r in q),
                                vaos=sorted(set(int(r["mesh_vaos"]) for r in q)),
                                blocks=sorted(set(int(r["crown_blocks"]) for r in q))))
        boats = [s for s in samples if s["world"] == "westlake"]
        island = [s for s in samples if s["world"] == "islet"]
        def counts(group, key):
            return sorted({v for s in group for v in s[key]})
        first, last = boats[0]["rss_mib"], boats[-1]["rss_mib"]
        gained = last - first
        self.check("inventory", "重复往返的渲染资源", "F3 返回后分别对比同镜头非过渡帧。六段舟上和五段屿上各自的网格 VAO、树冠块计数保持不变",
                   f"舟上 VAO {counts(boats, 'vaos')}，树冠块 {counts(boats, 'blocks')}。屿上 VAO {counts(island, 'vaos')}，树冠块 {counts(island, 'blocks')}",
                   len(boats) == TRIPS + 1 and len(island) == TRIPS and
                   all(len(counts(group, key)) == 1 for group in [boats, island] for key in ["vaos", "blocks"]))
        self.check("rss", "常驻内存观察", "首末舟上驻留内存中位数增加不超过 64 MiB。此阈值只用于识别短期大幅增长",
                   f"{first:.1f} → {last:.1f} MiB，变化 {gained:+.1f} MiB",
                   min(first, last) > 0 and gained <= 64, first_mib=first, last_mib=last, delta_mib=round(gained, 4))

    def pairs(self):
        profiles, hashes = {}, {}
        recorded = [(t, Path(s[6:]).name) for t, s in self.events if s.startswith("photo ")]
        markers = [(t, int(s.split()[1])) for t, s in self.events if s.startswith("mark ")]
        items = self.result["photo_pairs"] = []
        album = self.frames / "photos"
        if len(recorded) != len(self.route.photos):
            raise ValueError("照片数量与访客轨迹不一致")
        for i, item in enumerate(self.meta["pairs"]):
            n, filename = item["mark"], item["original"]
            original = album / filename
            if (Path(filename).name != filename or filename != recorded[i][1]
                    or item["restored"] != f"restore/{n}.ppm" or n != self.route.photos[i]
                    or [num for ts, num in markers if ts < recorded[i][0]][-1] != n):
                raise ValueError(f"照片 {n} 与按键事件不匹配")
            original_rgb = png_rgb(original)
            metrics = compare(original_rgb, ppm_rgb(self.frames / item["restored"]))
            data = profiles[n] = json.loads(read(original.with_suffix(".json")))
            hashes[n] = metrics["original_rgb_sha256"]
            restore = list(rows_of(self.logs / f"restore-{n}.csv"))
            errors = {}
            if len(restore) != 1 or restore[0]["world"] != 3 or not restore[0]["paused"]:
                errors["restored_pause"] = False
            if data["revision"] != self.cfg["revision"] or data["profile_version"] < 5:
                errors["source"] = [data["revision"], data["profile_version"]]
            for stage, row in [("capture", self.marks[n]), ("restore", restore[0])]:
                diff = profile_errors(data, row)
                if diff:
                    errors[stage] = diff
            items.append(dict(**item, title=self.route.marks[str(n)], **metrics,
                              profile_version=data["profile_version"], profile_errors=errors))
        unique = len(set(f for _, f in recorded))
        exact = sum(p["exact"] for p in items)
        inconsistent = [p["mark"] for p in items if p["profile_errors"]]
        total = len(self.route.photos)
        self.check("profiles", "随片参数与两侧 CSV", "11 份 X 配置逐份对比原帧和独立复拍。视点、时间、季节、天气、光照、湿雪、船速和书签匹配，复拍首帧暂停",
                   f"不同文件名 {unique} 个，参数异常标记 {inconsistent or '无'}",
                   len(items) == unique == total and not inconsistent and
                   len(list(album.glob("*.json"))) == total and len(list(album.glob("*.png"))) == total)
        self.check("rgb", "原照与复拍逐像素比较", "逐个 PNG 验证 CRC 并解码 RGB，与对应 P6 复拍的全部 6,220,800 个通道值严格相等",
                   f"{exact}/{total} 组逐字节一致，差异通道合计 {sum(p['channels_changed'] for p in items):,}",
                   exact == total)
        paired = [109, 111, 113, 114]
        changed = {n: sorted(k for k in set(profiles[n]) | set(profiles[109])
                             if profiles[n].get(k) != profiles[109].get(k)) for n in paired[1:]}
        n_hash = len(set(hashes[n] for n in paired))
        self.check("retained", "四次独立 X 保存的雪舟", "F3 前、返回后、首次和第五次回湖，原照 RGB 与完整 JSON 内容均一致",
                   f"4 张照片共 {n_hash} 种 RGB 摘要，差异属性 {sum(len(v) for v in changed.values())} 项",
                   n_hash == 1 and not any(changed.values()), changed_keys=changed)
        contrast = [105, 107, 108, 1081, 109, 115, 1151, 116]
        self.check("different", "不同操作的画面", "雨夜、雨雪交替、舟上转镜前后、续航、上岸、初访与返程茶席这八个状态各有不同的 RGB 摘要",
                   f"不同画面 {len(set(hashes[n] for n in contrast))} / 8",
                   len(set(hashes[n] for n in contrast)) == len(contrast))
