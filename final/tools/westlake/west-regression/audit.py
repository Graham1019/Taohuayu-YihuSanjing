"""Render evidence-based Chinese and JSON reports next to machine-readable telemetry."""
import os
from pathlib import Path
from urllib.parse import quote

from checks import Audit, NAMES, WORLDS
from evidence import make_index
from run import save


def markdown(a, previews):
    def link(relative):
        return quote(Path(os.path.relpath(a.frames / relative, a.logs)).as_posix(), safe="/.-_")
    report = a.result
    count = sum(t["passed"] for t in a.tests)
    cfg = a.cfg
    run_seconds = sum(r["wall_s"] for r in a.meta["runs"])
    rows = ["# 壶中西湖 · 跨场景回归", "",
            f"**{count}/{len(a.tests)} 项自动检查通过**。主进程记录 {report['frames']:,} 帧，"
            f"{len(report['passages'])} 次单程切换，独立复拍 {len(report['photo_pairs'])} 张照片。", "",
            f"{report['started_utc'].split('.')[0]} UTC 启动，子进程累计 {run_seconds:.1f} 秒。"
            f"程序版本 `{cfg['revision']}`，{cfg['renderer']}，OpenGL {cfg['api']}，1920×1080，"
            f"初始 {cfg['samples']}× MSAA。", "",
            f"`{report['executable']}` 的 SHA-256 为 `{report['sha256']}`。", "",
            "[JSON 结果](summary.json) · [运行参数](capture.json) · [访客输入轨](visit.txt) · "
            "[逐帧 CSV](visit.csv) · [事件记录](visit.csv.events) · [环境](visit.csv.txt) · [程序输出](visit.log)", ""]
    if not report["passed"]:
        rows += ["**需复查** " + "、".join(t["title"] for t in a.tests if not t["passed"]), ""]
    if a.notes:
        rows += ["## 运行观察", ""] + ["- " + line for line in a.notes] + [""]
    rounds = {"run": "运行与切换", "island": "场景进度与天候", "camera": "行舟、镜头与回访",
              "inventory": "资源观察", "profiles": "X 留影与复拍"}
    for t in a.tests:
        if t["id"] in rounds:
            rows += ["", "## " + rounds[t["id"]], "",
                     "| 项目 | 结果 | 本次记录 | 通过条件 |", "|---|---|---|---|"]
        state = "通过" if t["passed"] else "**失败**"
        rows.append(f"| {t['title']} | {state} | {t['observed']} | {t['criterion']} |")
    rows += ["", "## 原照、配置与复拍帧", "",
             "原照由访客按 X 在界面叠加前保存，复拍使用同一可执行文件另开进程，载入原始 JSON 并抓取首帧。"
             "下表比较解码后的全部 RGB 通道。参数差异和 RGB 摘要见 JSON 结果。", "",
             "| 标记与拍摄场景 | 原照及参数 | 独立复拍 | 差异通道 | 最大通道差 | 参数 |",
             "|---|---|---|---:|---:|---|"]
    for item in report["photo_pairs"]:
        n = item["mark"]
        original = Path("photos") / item["original"]
        state = "匹配" if not item["profile_errors"] else "异常"
        rows.append(f"| {n} {item['title']} | [PNG]({link(original)}) · [JSON]({link(original.with_suffix('.json'))}) | "
                    f"[P6]({link(item['restored'])}) · [CSV](restore-{n}.csv) · [日志](restore-{n}.log) | "
                    f"{item['channels_changed']:,} | {item['max_error']} | {state} |")
    rows += ["", "## 同镜头重复往返的资源样本", "",
             "仅统计 F3 返回后至第五次回湖的稳定帧，不计遮蔽切换。各场景分别比较。"
             "RSS 为进程常驻内存中位数，包含驱动和分配器影响。它与网格 VAO、树冠块数量都不能证明长期无泄漏。", "",
             "| 场景序号 | 场景 | 稳定帧数 | 网格 VAO | 树冠块 | RSS（MiB） |", "|---:|---|---:|---:|---:|---:|"]
    for s in report["inventory"]:
        rows.append(f"| {s['epoch']} | {NAMES[WORLDS.index(s['world'])]} | {s['frames']} | "
                    f"{', '.join(map(str, s['vaos']))} | {', '.join(map(str, s['blocks']))} | {s['rss_mib']:.2f} |")
    rows += ["", "## 逐次切换时序", "",
             "时间从主循环开始算起。响应和首个目标帧以程序交换缓冲后的事件为准，相对受理计时。"
             "这里没有测量屏幕扫描、输入设备或显示器延迟。", "",
             "| 次序 | 路线 | 受理（秒） | 首次响应（毫秒） | 目标首帧（毫秒） | 完成（秒） |",
             "|---:|---|---:|---:|---:|---:|"]
    for s in report["passages"]:
        src, dest = (NAMES[WORLDS.index(s[k])] for k in ("source", "dest"))
        rows.append(f"| {s['serial']} | {src} → {dest} | {s['accepted_s']:.3f} | {s['response_ms']:.2f} | "
                    f"{s['first_target_ms']:.2f} | {s['settled_s']:.3f} |")
    rows += ["", "## 带界面的操作帧", "",
             "按访客操作顺序从左至右、从上到下排列。缩览每四行、每四列直接取一个像素，最后一行空格留黑。"
             "点击下方标签查看原始 P6 帧。", ""]
    for i, (image, marks) in enumerate(previews, 1):
        rows += [f"![操作帧 {i}]({link(image)})", ""]
        for start in range(0, len(marks), 3):
            row = marks[start:start + 3]
            rows += [" · ".join(f"[{n} {a.route.marks[n]}]({link('stills/' + n + '.ppm')})" for n in row), ""]
    rows += ["## 适用范围", "",
             "本轮通过隐藏 OpenGL 窗口调用访客输入处理函数，关闭声音与垂直同步。首次入湖指该进程第一次构建西湖场景，"
             "系统和驱动缓存未清除。结果只覆盖列明的程序和设备，不包括真实键鼠、音频、其他平台、最终发布包签收或长期稳定性。", ""]
    (a.logs / "summary.md").write_text("\n".join(rows), encoding="utf-8")


def analyse(logs, frames):
    a = Audit(logs, frames)
    a.base()
    a.portals()
    a.visit()
    a.boat()
    a.inventory()
    a.pairs()
    a.result["passed"] = all(t["passed"] for t in a.tests)
    previews = make_index(frames, a.route.marks)
    a.result["previews"] = dict(previews)
    save(logs / "summary.json", a.result)
    markdown(a, previews)
    for t in a.tests:
        if not t["passed"]:
            print("未通过", t["id"], t["observed"])
    print(f"{sum(t['passed'] for t in a.tests)}/{len(a.tests)} 项通过，详见日志目录 summary.md")
    return 0 if a.result["passed"] else 1
