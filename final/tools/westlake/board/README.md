# 桃花源 · 壶中西湖　照片与取景

`build.py` 将成对的实机画面、分镜表和项目地理资料整理成可直接打开的中文离线参考板。生成时不联网，不读取网上照片缓存。打开成品的 `index.html` 即可查看，目录中各文件保持相对位置。

## 从项目根目录生成

需要 Python 3.10 或更高版本和 Pillow 9.1 或更高版本。此处以 macOS 的渲染程序路径为例。先固定项目版本，再运行分镜。若已把本目录的 `slate.txt` 并入其他分镜并完成导出，可直接使用那次输出。

```sh
build-release/bin/CGFinalProject --hidden --no-vsync --silent --width 1920 --height 1080 --clean --slate final/tools/westlake/board/slate.txt --survey build-final/board-frames

python3 final/tools/westlake/board/build.py --frames build-final/board-frames --out build-final/photo-board
```

`--frames` 目录包含 `stations.csv` 和 `plate-01-live.png`、`plate-01-grey.png` 至 `plate-20-grey.png`。同名 PPM 同样可读，两者并存时优先 PNG。PNG 保持原文件，PPM 只做无损 PNG 封装。允许输入中另有其他分镜。输出目录应为空或尚不存在，以免混入上次的图片。

默认资料目录为源码内的 `final/westlake/geo/atlas`。另存脚本时，请将 `build.py`、`notes.py`、`page.html`、`slate.txt` 放在一起，并用 `--atlas` 指向含 `GeoAnchor.csv`、`PhotoReference.csv`、`PhotoFit.csv`、`NOTICE.md` 的资料目录。交付成品时只需复制 `--out` 生成的目录。

## 本机个人版

```sh
python3 final/tools/westlake/board/build.py --frames build-final/board-frames --out build-final/photo-board-personal --private-previews build-study/refs
```

只有指定 `--private-previews` 才加入个人照片。输入必须是 30 张已经缩小的 `_K1A*.jpg` 工作小样，不接受长边大于 1024 像素的输入或符号链接。生成器按清单逐张读取，输出长边至多 640 像素的 JPEG，重建像素后移除 EXIF 等元数据。不会读取同目录中 O、T、D 编号的出版物照片。个人版仅供本人离线查看，请勿公开发布、推送或随源码散发。

## 阅读方式

- 默认打开雷峰夕照。取景页含十景及六处补充取景。点击任一画面放大，在同一窗口切换实拍、灰模、滑动对照和实机成片。可按方向键切换，Esc 关闭。灰模与实机共享相机和时刻，实拍保留各自的原始取景。编号 11 至 13 为西泠桥、迎薰阁和金沙堤玉带桥方向的候选考辨。
- 参考板可直接定位到 `index.html#plate-11`、`index.html#photos` 或 `index.html#about`。照片可按文件编号、场景、形态、来源或焦距检索，支持列表和图录。
- 链接版只有 CG 图片与文字记录。使用“选择照片目录”或“选择照片文件”读取本地 JPG、PNG、WebP。按原文件名、O/T/D 编号或原图链接末端的文件名匹配。重名记录保持原状。浏览器仅在当前页面持有临时文件句柄，刷新后需重新选择。
- 两版均不内嵌出版物照片。点击“从原站载入”只请求当前一张图。来源页、原图及地图链接也会访问相应站点。原站失效或防盗链时，可改看文字、打开来源页或选择自己已有的本机文件。
- 相机位置由本次导出读取，经纬度从项目局部坐标换算。实拍者站位未独立核准。地物基准点、参考底图和历史机位拟合分开列出。拟合表沿用研究期画幅，不能直接当作成片的像素误差或测量精度。

平湖秋月的第 03 组从晚霞进入星夜，分镜末尾的 `hour-to 2 1.162` 表示相机曝光前让环境按运行时的时间常数过渡 1.162 秒。表中另记起始时段、经过秒数和正午、晚霞、星夜、清晨权重。灰模和实景必须相同。

## 复核

生成前会核对 40 个帧名、灰模开关、姿态、视场、分辨率、天气、时间、种子和画质。缺帧、同名重复、像素完全相同、机位不匹配、未知照片或地物编号都会中止生成。校验检查基于相机记录及图像文件，不能替代观看最终画面。冻结前若调整构图，请同步检查 `notes.py` 中的画面说明。

成品附带 60 行照片表、40 行相机表、所用地物、历史拟合记录、分镜表、地理署名和 `SHA256SUMS`。可在输出目录执行以下命令检查完整性。

```sh
shasum -a 256 -c SHA256SUMS
```
