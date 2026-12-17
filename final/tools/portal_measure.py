"""Paired scenes and continuous portal timings. Standard library, no retiming.

Provide a fresh directory, a Release executable and the reference executable
from the merged island tree. Reanalyse an existing dataset with --analyse.
"""
from pathlib import Path
import argparse
import bisect
import hashlib
import json
import re
import subprocess
import sys
import time
from analyse import load, q, describe, write


def run(folder, exe, ref, sha):
    folder.mkdir(parents=True, exist_ok=False)
    tracks = folder/"input"
    subprocess.run([sys.executable, str(Path(__file__).with_name("portal_tracks.py")), str(tracks)], check=True)
    baseline = "aac5d9888273240d34816c363fa7d1c0b7bda711"
    ids = {"reference": baseline, "source": sha}
    for k, path in [("new", exe), ("before", ref)]:
        ids[k+"_sha256"] = hashlib.sha256(path.read_bytes()).hexdigest()
    (folder/"builds.json").write_text(json.dumps(ids, indent=2)+"\n")
    plan = []

    def sample(tag, seconds, extra, before=False):
        log = folder/(tag+".csv")
        args = ["--hidden", "--no-vsync", "--width", "1920", "--height", "1080",
                "--seconds", str(seconds), "--log", str(log), *map(str, extra)]
        plan.append(dict(tag=tag, source=baseline if before else sha, arguments=args))
        (folder/"runs.json").write_text(json.dumps(plan, indent=2)+"\n")
        print(time.strftime("%H:%M:%S"), tag, flush=True)
        with (folder/(tag+".log")).open("w") as out:
            subprocess.run([str(ref if before else exe), *args], stdout=out, stderr=subprocess.STDOUT,
                           check=True, timeout=seconds*4 + 60)
        if "GL_errors=0" not in (folder/(tag+".log")).read_text():
            raise RuntimeError(tag+" did not reach clean shutdown")

    # Rotate the order. Each point gets an independent process, with the
    # same camera, season, bloom, viewport and visible HUD in all versions.
    for i, order in enumerate([("base","off","hover"), ("hover","base","off"), ("off","hover","base")], 1):
        for case in order:
            extra = [] if case == "base" else ["--replay",tracks/(case+".txt")]
            sample(f"{case}-{i}", 14, ["--full", *extra], case=="base")
    sample("idle", 14, ["--full"])
    for case in ("off","hover"):
        sample(case+"-passes", 14, ["--passes","--full","--replay",tracks/(case+".txt")])
    sample("twenty", 113, ["--full","--replay",tracks/"twenty.txt","--wave",folder/"twenty.wav"])
    for case, mode in (("passages", []), ("eco", ["--eco"])):
        sample(case, 20, ["--full","--passes","--replay",tracks/"three.txt",*mode])
    for case, old in (("range-base", True), ("range-new", False)):
        sample(case, 12, ["--trees","512","--case","wide"], old)


def require(value, label):
    if not value:
        raise ValueError(label)


def timing(log):
    """All events are stamped on the main thread with GLFW's monotonic time."""
    result = {}
    start = None
    down = release = None
    for line in log.splitlines():
        stamp, entry = line.split(" ", 1)
        if entry == "first loop":
            start = float(stamp)
        if start is None:
            continue
        at = float(stamp) - start
        if entry == "press probe":
            down = at
        if entry == "release probe":
            release = at
        found = re.fullmatch(r"passage (\d+) (.+)", entry)
        if not found:
            continue
        n, name = int(found[1]), found[2]
        trip = result.setdefault(n, {})
        if name.startswith("accepted from"):
            trip.update(pressed=down, release=release, accept=at, origin=name.split()[-1])
        elif name.startswith("commit_ms "):
            trip["commit_ms"] = float(name.split()[-1])
        else:
            require(name not in trip, f"duplicate event {n} {name}")
            trip[name] = at
    return result


def summarise(folder):
    report, swaps, windows = [], [], []
    cases = {}
    for item in json.loads((folder/"runs.json").read_text()):
        tag = item["tag"]
        path = folder/(tag+".csv")
        rows = list(load(path))
        require(all((r["width"],r["height"]) == (1920,1080) for r in rows), tag+" framebuffer")
        require(all(r["msaa"] == (0 if tag == "eco" else 4) for r in rows), tag+" samples")
        meta = dict(line.split("=",1) for line in (folder/(tag+".csv.txt")).read_text().splitlines())
        require(meta["vsync_requested"] == "0" and meta["recording"] == "0", "unexpected recording")
        events = (folder/(tag+".csv.events")).read_text()
        old = tag.startswith("base") or tag=="range-base"
        if not old:
            require(all((r["world"]==0)==(r["mirror_draws"]>0 and r["water_faces"]>0) for r in rows), tag+" water")
        full = tag in ("twenty","passages","eco")
        subset = [r for r in rows if full or r["start_s"] >= 2]
        report.append(describe(tag, subset))
        if re.fullmatch(r"(base|hover|off)-[123]", tag):
            require(all(r["bloom_s"]>=9.34 and r["trees"]==8 and r["spring"]==1 and
                        abs(r["eye_z"]-69)<.002 and abs(r["fov"]-23.27)<.001 for r in rows), tag+" scene")
            cases.setdefault(tag.split("-")[0], []).extend(subset)
        if not full:
            continue
        passes = timing(events)
        trips = 40 if tag=="twenty" else 6
        require(list(passes)==list(range(1,trips+1)), tag+" request count")
        require(rows[-1]["world"]==0 and rows[-1]["epoch"]==trips+1 and rows[-1]["passage"]==0,
                tag+" return to island")
        require(events.count("reveal stone")==trips, tag+" reveal centres")
        times = [r["start_s"] for r in rows]
        for j, tr in passes.items():
            pressed = tr["pressed"]
            released = tr["release"]
            accepted = tr["accept"]
            first = tr["first response swap"]
            arrived = tr["first target swap"]
            end = tr["settled"]
            require(pressed<=released<=accepted<first<arrived<end, tag+" serial "+str(j))
            # Include the entire frames processing down and up as well as
            # the very first settled frame. Do not cut off any slow frames.
            lo = max(0, bisect.bisect_right(times, pressed)-1)
            hi = bisect.bisect_right(times, end)
            span = rows[lo:hi]
            require(span and span[0]["epoch"]==j and span[-1]["epoch"]==j+1, tag+" incomplete handoff")
            in_flight = [r for r in span if r["passage"]==j]
            target = next(r for r in in_flight if r["epoch"]==j+1)
            require(.76<=target["passage_time"]<=1.06 and
                    all(r["passage_time"]>=.76 for r in in_flight if r["epoch"]==j+1), tag+" exposed target")
            for world in (0,1):
                for field in ("sim_s","bloom_s","released","spring","summer","autumn","winter"):
                    require(len({r[field] for r in in_flight if r["world"]==world})==1, tag+" unfrozen "+field)
            frame = [r["frame_ms"] for r in span]
            swaps.append(dict(run=tag,serial=j,origin=tr["origin"],accepted_s=accepted,
                              release_response_ms=(first-released)*1000,first_target_ms=(arrived-released)*1000,
                              release_pick_ms=(accepted-released)*1000,
                              duration_ms=(end-accepted)*1000,commit_ms=tr["commit_ms"],
                              from_frame=int(span[0]["index"]),to_frame=int(span[-1]["index"]),
                              target_frame=int(target["index"]),target_wall_ms=target["frame_ms"],
                              p50=q(frame,.50),p95=q(frame,.95),p99=q(frame,.99),worst=max(frame),
                              rss_end_mib=span[-1]["rss_mib"],max_mesh_vaos=max(int(r["mesh_vaos"]) for r in span),
                              crown_blocks=int(target["crown_blocks"]),peak_audio_voices=int(max(r["sound_active"] for r in span)),
                              max_instance_bytes=int(max(r["instance_bytes"] for r in span))))
            windows.append((tag,j,span))
        report.append(describe(tag+"-first", next(w for t,j,w in windows if t==tag and j==1)))
        for label, keep in (("first-return",lambda j:j==2), ("hot",lambda j:j>=3),
                            ("to-grove",lambda j:j>=3 and j%2==1), ("to-islet",lambda j:j>=4 and j%2==0)):
            report.append(describe(tag+"-"+label,[r for t,j,w in windows if t==tag and keep(j) for r in w]))
    for tag, rows in cases.items():
        report.append(describe(tag+"-pooled", rows))
    write(folder/"summary.csv", report)
    write(folder/"handoffs.csv", swaps)
    for r in report:
        print(f"{r['label']:24s} n={r['n']:5d} P50 {r['p50']:6.2f} P95 {r['p95']:6.2f} "
              f"P99 {r['p99']:6.2f} max {r['worst']:6.2f}")


if __name__ == "__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder",type=Path)
    parser.add_argument("--exe",type=Path)
    parser.add_argument("--reference",type=Path)
    parser.add_argument("--sha",help="source commit of --exe")
    parser.add_argument("--analyse",action="store_true")
    args=parser.parse_args()
    if not args.analyse:
        if not (args.exe and args.reference and re.fullmatch(r"[0-9a-f]{40}", args.sha or "")):
            parser.error("provide --exe, --reference and --sha")
        run(args.folder,args.exe.resolve(),args.reference.resolve(),args.sha)
    summarise(args.folder)
