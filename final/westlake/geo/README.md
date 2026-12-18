# 西湖地理数据与复验

[离线图册](atlas/index.html) · [测量说明](atlas/README.md) · [文献和照片来源](atlas/sources.md) · [数据许可](NOTICE.md)

游戏离线读取 `final/assets/WestLake.bin`。运行和常规编译均不需要 Python、制图字体、地图联网或商业 API 密钥。地形、城市、相机、照片参考各自记录其来源，避免把设计机位当作测绘坐标。

## 用随附数据复现

从仓库根目录执行。下面为实际核验的 macOS ARM64 与 Python 3.11.17 / GEOS 3.14.1 流程。已有 Release 构建时直接使用同一编译选项与 GLM 版本。Windows 运行包不需要此离线流程。

```sh
G=final/westlake/geo
T=build-geo
python3.11 -m venv "$T/env"
PY="$T/env/bin/python"
"$PY" -m pip install -r "$G/check/requirements.txt"
"$PY" "$G/survey.py"
"$PY" "$G/skyline.py"
"$PY" "$G/bake.py" "$T/rebuilt.bin"
cmp "$T/rebuilt.bin" final/assets/WestLake.bin
shasum -a 256 "$T/rebuilt.bin"
```

其中 survey.py 与 skyline.py 会重新生成 Anchors.inl、anchors.csv 和 City.inl。已用相同依赖在独立文件上重烘并执行逐字节比较。几何库版本影响取整、缓冲和三角剖分，跨系统哈希若变化须核对输出，不能只按哈希断言几何错误。Triangle 仅作本课程非商业离线剖分工具，未链接或随游戏分发，另用时查阅 [Triangle 使用条款](https://www.cs.cmu.edu/~quake/triangle.html)。

```sh
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release --target orchard
c++ -std=c++17 -O3 -Wall -Wextra -Wl,-dead_strip \
    -I final/include -I final/westlake -I include -I build-release/vendor/glm-1.0.3 \
    "$G/check/Probe.cpp" build-release/liborchard.a -framework AudioToolbox -o "$T/atlas_probe"
"$PY" "$G/check/measure.py" "$T/atlas_probe" "$T/audit"
"$PY" "$G/check/atlas.py" "$T/atlas_probe" "$T/audit"
"$PY" "$G/check/profiles.py" "$T/atlas_probe" "$T/audit"
"$PY" "$G/check/gallery.py"
```

图表使用本机宋体、冬青黑体、Georgia。其他系统设置 `ATLAS_CJK` 为可用的中文 TrueType 字体路径。Probe 链接工程的 World、建筑、植被和航行代码，未启用 OpenGL。地形取样直接查询程序装入的三角形。每次刷新数字表后重绘图册，PhotoReference.csv、sources.md 与本文为人工审读记录，不由测量脚本改写。

## 自行检查原始数据

附带压缩数据的矢量快照、地形子集和脚本已足够离线复算。原始 XML 可能含贡献者标识，故仅提供筛选后的数据库。按 [OSM 许可](https://www.openstreetmap.org/copyright) 与 [API 使用规则](https://operations.osmfoundation.org/policies/api/) 使用公开数据，优先复用快照。大范围更新请使用区域提取服务。下表列出当时读取的 API 0.6 小范围地图和公开的 Copernicus DSM 地址。日期为 2026-12-18，时区 Asia/Shanghai。网络快照会随贡献者编辑改变。

| 原始文件及入口 | 经度西、纬度南、经度东、纬度北 | 原始响应 SHA-256 |
|---|---|---|
| [lake_n.osm](https://api.openstreetmap.org/api/0.6/map?bbox=120.114,30.244,120.163,30.264) | 120.114,30.244,120.163,30.264 | cbc3c77a78e4fa0063e73dc2bd28b854bb93d77319ebf9f04c1c0ad018c82f50 |
| [lake_s.osm](https://api.openstreetmap.org/api/0.6/map?bbox=120.114,30.221,120.163,30.244) | 120.114,30.221,120.163,30.244 | ea85813246aeb5f408f8041d5cb333954873ccd44c84fdc2f7ebe9f235d2dc4a |
| [hill.osm](https://api.openstreetmap.org/api/0.6/map?bbox=120.074,30.223,120.114,30.256) | 120.074,30.223,120.114,30.256 | daa2f8d381ecd42a3da85b18cdee3a6a4f4febc42af745e4d033be95b8838594 |
| [hill_s.osm](https://api.openstreetmap.org/api/0.6/map?bbox=120.08,30.207,120.114,30.223) | 120.08,30.207,120.114,30.223 | 7aea67323f09d1f0018a2866506ebea55f90eeb161adbc1c899069845a8bb9d4 |
| [yuhuang-top.osm](https://api.openstreetmap.org/api/0.6/map?bbox=120.1361,30.2144,120.1443,30.2260) | 120.1361,30.2144,120.1443,30.2260 | c17aae314f40a620ae932f711a0c0eaea09030b67b1945422100956bd23d37a1 |
| [city_n.osm](https://api.openstreetmap.org/api/0.6/map?bbox=120.163,30.244,120.2,30.263) | 120.163,30.244,120.2,30.263 | 14b02b0645a4f63fd7634fbedd9c5416b3f96b511246f75926a23d71529f9819 |
| [city_s.osm](https://api.openstreetmap.org/api/0.6/map?bbox=120.163,30.224,120.2,30.244) | 120.163,30.224,120.2,30.244 | 80e0e883203a6aae8285e3e5a909fae2cac4765daf98ab4c9e82ab6a08995b82 |
| [city_wulin.osm](https://api.openstreetmap.org/api/0.6/map?bbox=120.134,30.264,120.166,30.284) | 120.134,30.264,120.166,30.284 | 1cbc85bf9cc27daa1a2099902a4c4b57c0c5da39097bd5720f9042c12a34e8aa |
| [city_e.osm](https://api.openstreetmap.org/api/0.6/map?bbox=120.166,30.263,120.202,30.282) | 120.166,30.263,120.202,30.282 | 9c3d7968c93cd984d5ecd8149e1527091b5e08d806115ee87ea039b07f5da964 |
| [city_cbd.osm](https://api.openstreetmap.org/api/0.6/map?bbox=120.2,30.223,120.222,30.252) | 120.2,30.223,120.222,30.252 | 4dfb8605e36a3fab36c2a4bb9726c5bf729a708654145e70f7474c932d2d17a4 |
| [dem.tif](https://copernicus-dem-30m.s3.amazonaws.com/Copernicus_DSM_COG_10_N30_00_E120_00_DEM/Copernicus_DSM_COG_10_N30_00_E120_00_DEM.tif) | N30 E120 | 929b54f8bb3a51910e4a6b4ac9f052a607245fd0e43a0846b5501663d18af010 |

需要重新提取时，先将核准的 XML 和 TIF 依上表文件名保存到同一目录，然后在工作副本中运行以下命令。它们会覆盖随附的筛选快照，重新烘焙之前需人工核对变动的 OSM 对象、桥跨和嵌套水面。

```sh
"$PY" "$G/collect.py" "$T/raw"
"$PY" "$G/skyline.py" --extract "$T/raw"
```

- `survey.geojson.gz` 保存 1,975 个 WGS84 要素。南部补取区只保留两个山峰节点和三个建筑或用地轮廓。岳湖西侧水上栈道 w975869928 单列为 jetty，避免当作地形路面重复铺装。站点 ID 前缀 n、w、r 分别指节点、线或面、关系。对闭合环按面积从大到小作对称差，保留小瀛洲内水。离散池塘取主要区域内有效的 180 ㎡ 以上闭合水体。附加关系按完整性筛选。
- `city.geojson.gz` 是东岸与东北城区的 4,659 项楼体快照。原高度缺失时以层数或区段估算。北高峰远景寺院的 5 个轮廓中心及方向直接摘自 hill.osm 中的 w138576174、w138576180、w676045759、w676045760、w676045761，列于 Skyline.inl。
- `glo30.npz` 保存原始栅格的 600 行 800 列高程。列 i、行 j 对应 WGS84 经度 `120 + (80+i)/3600`、纬度 `31 - (2420+j)/3600`。按点采样，未平移半像元。地形建模用高斯平滑、湖面归零、减去 3.1 m 经验冠层偏置、城市抑制、峰顶约束和局部整坡。
- `WestLake.bin` 是小端格式。开头 8 字节 WLXH2026 和 3 个 uint32 计数。顶点为 4 个 float，按 x、y、z、到岸有符号距离存储。每个三角形为 3 个索引与 1 个地表类别，均为 uint32。每个路段为 6 个 float，保存两端 xz、宽度和路径标志。通过点查询按实际三角形重心插值，桥面由 World 另行查询。
