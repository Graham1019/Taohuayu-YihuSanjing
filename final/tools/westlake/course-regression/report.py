"""Make the results readable beside the raw evidence, using relative links."""
import os
from pathlib import Path
from urllib.parse import quote

NAMES = {"bloom": "B、右键风、R", "study": "暂停检查花叶与石刻", "camera": "键鼠、步行与画质",
         "seasons": "桃花屿四季", "forest": "多树林场", "snapshots": "固定镜头",
         "journey": "单瓣离枝跟踪", "smoke": "程序内置自检"}
BOUNDARIES = [
    "隐藏窗口以真实 OpenGL 绘制。五条输入轨调用程序的访客输入处理函数，未注入系统键鼠事件。定机位、单瓣导览和内置自检是独立场景。",
    "春瓣按粒子 ID、源花、瓣号和缺瓣位验证。秋季只查飘叶、地面叶、风和雪的可观察状态，不能据此推断源叶永久缺位。",
    "T 控制花瓣透光。叶片检查正面、背面、侧面和 L 灯光。换角度同时会换背景，双面材质的观感请查看原帧。",
    "本结果仅针对列明的可执行文件和本次运行条件。没有验证课程报告、物理键鼠、系统权限、发包流程或其他平台，也不代替人工验收和课程评分。"
]


def write(e):
    def link(item):
        return quote(Path(os.path.relpath(e.frames / item, e.logs)).as_posix(), safe="/.-_")

    gallery = ["# 原始帧索引", "", "每页从左至右、从上到下，末行不足的空位留黑。缩览每三行、每三列直接取样，点击编号或英文名可读取完整 P6 原帧。", ""]
    for key, items in e.result["previews"].items():
        name = key.split("-")[1]
        title = NAMES[name] + " " + key.split("-")[-1].split(".")[0]
        gallery += ["## " + title, "", f"![{title}]({link(key)})", ""]
        for i in range(0, len(items), 3):
            gallery += [" · ".join(f"[{e.labels.get(item, Path(item).stem)}]({link(item)})" for item in items[i:i + 3]), ""]
    (e.logs / "gallery.md").write_text("\n".join(gallery), encoding="utf-8")

    passed = sum(c["passed"] for c in e.checks)
    total = len(e.checks)
    result = "全部通过" if e.result["passed"] else "有项目未通过"
    env, capture = e.conditions, e.capture
    lines = ["# 桃花源 · 原作业定向回归", "",
             f"**{passed}/{total} 项自动检查通过**，{len(e.result['frames'])} 张取证帧，{len(e.warnings)} 条观察。", "",
             f"本次自动检查{result}。时间为 {capture['started_utc'].split('.')[0]} UTC，版本 `{env['revision']}`。", "",
             f"{env['renderer']}，OpenGL {env['api']}，{env['display']}。初始 {env['samples']}× MSAA，"
             f"阴影边长 {env['shadow']}，隐藏窗口，关闭垂直同步与音频。", "",
             f"`{capture['executable']}` 的 SHA-256 为 `{capture['executable_sha256']}`。", "",
             "[原帧和缩览](gallery.md) · [机器可读结果](summary.json) · [采集参数](capture.json) · "
             "[成品资源](verified.txt) · [题石网格](stone.json) · [轨迹逐帧数据](journey.csv.tracking.csv)", ""]
    if not e.result["passed"]:
        lines += ["**需复查** " + "、".join(c["title"] for c in e.checks if not c["passed"]), ""]
    if e.warnings:
        lines += ["## 运行观察", ""] + ["- " + line for line in e.warnings] + [""]
    lines += ["## 判据与实测", "", "变化比例按横纵各隔四个像素抽样，任一 RGB 通道相差超过 4/255 即计作变化。"
              "中央区域为花或单字近景中部宽约 20%、高约 69% 的窗口，亮度采用 RGB 简单平均。红色样本要求 R 大于 G 和 B 中较大者的 1.6 倍，且比 G 高出 20 以上。", ""]
    sections = {"capture": "运行条件", "stone": "真实阴刻", "bloom": "开花", "wind": "风与离枝",
                "pause": "双面、透射与光照", "mouse": "镜头与走动", "seasons": "四季、规模与其他交互"}
    for check in e.checks:
        if check["id"] in sections:
            lines += ["", "### " + sections[check["id"]], "",
                      "| 项目 | 结果 | 实测 | 通过条件 |", "|---|---|---|---|"]
        state = "通过" if check["passed"] else "**未通过**"
        lines += [f"| {check['title']} | {state} | {check['observed']} | {check['criterion']} |"]
    lines += ["", "## 多树短时取样", "",
              "每档切换后等待 0.28 秒，再取 0.95 秒。帧间隔包含取证开销，不能据此推算其他机器或分辨率的帧率。", "",
              "| 株数 | 主视图可见 | 主视图三角形 | 样本帧 | 中位数（毫秒） | P95（毫秒） |", "|---:|---:|---:|---:|---:|---:|"]
    for b in e.result["forest_samples"]:
        m = b["ms"]
        timing = f"{m['samples']} | {m['p50']:.2f} | {m['p95']:.2f}" if m else "0 | — | —"
        lines += [f"| {b['trees']} | {b['shown']} | {b['main_triangles']:,} | {timing} |"]
    lines += ["", "## 原始记录", "", "| 组别 | 帧数 | 输入和运行日志 |", "|---|---:|---|"]
    for key, m in e.metrics.items():
        links = [f"[帧]({key}.csv)", f"[事件]({key}.csv.events)", f"[环境]({key}.csv.txt)", f"[输出]({key}.log)"]
        if (e.logs / (key + ".txt")).exists():
            links.insert(0, f"[输入轨]({key}.txt)")
        elif key == "snapshots":
            links.insert(0, f"[相机及光源]({link('snapshots/cameras.csv')})")
        lines += [f"| {NAMES[key]} | {m['frames']:,} | " + " · ".join(links) + " |"]
    lines += ["", "## 适用范围", ""] + ["- " + note for note in BOUNDARIES] + [""]
    (e.logs / "summary.md").write_text("\n".join(lines), encoding="utf-8")
