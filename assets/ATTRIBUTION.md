# Asset attribution

## Sky panorama

- Local file: `textures/sky/sky_panorama.jpg`.
- Original asset: Kloppenheim 05 (Pure Sky), Poly Haven.
- Source page: https://polyhaven.com/a/kloppenheim_05_puresky
- Direct official 8K tone-mapped JPG: https://dl.polyhaven.org/file/ph-assets/HDRIs/extra/Tonemapped%20JPG/kloppenheim_05_puresky.jpg
- Creators: Greg Zaal (Original), Jarod Guest (Sky Edits), confirmed by the asset page and official metadata.
- License: CC0 1.0. https://polyhaven.com/license and https://creativecommons.org/publicdomain/zero/1.0/
- Accessed: 2026-10-05 (Asia/Shanghai).
- Downloaded unmodified; local filename changed only. Original dimensions 8192×4096, 3-channel JPEG, 15,899,272 bytes.
- Official MD5 from metadata: `eb5ccb8e34091820dbe96679bcbc6e4f`; downloaded file matches.
- Purpose: equirectangular sky environment sampled on SphereMesh. This is the author's sky-only edited panorama, including its edited lower hemisphere; no ground texture is supplied by this file.
- Asset metadata consulted: https://api.polyhaven.com/info/kloppenheim_05_puresky and https://api.polyhaven.com/files/kloppenheim_05_puresky
- Powered by Poly Haven: https://polyhaven.com (credit for use of the public metadata API).

The course shader sources in `shaders/` are project code rather than external image assets.


## Grass textures (Stage 2A)

All three use official 1K diffuse JPGs, 1024×1024, RGB (3 channels). Downloaded copies are unmodified; only filenames changed. Accessed 2026-10-05 (Asia/Shanghai).

### textures/grass/grass_01.jpg

- Asset: Leafy Grass
- Source page: https://polyhaven.com/a/leafy_grass
- Creator: Charlotte Baglioni
- License: CC0 1.0, https://polyhaven.com/license
- Original downloaded resolution / local resolution: 1024×1024 (official 1K version; asset library also offers higher resolutions).
- Modified: No resampling, recoloring, or other image edits.
- Download: https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/leafy_grass/leafy_grass_diff_1k.jpg
- Official and local MD5: `0dbc071e91d6905edfcfbe8eb785a1ab`
- Local SHA-256: `cfa40bc9d9417d1852db8753a8d5917f110c40101179f63543c382e39bc05e4a`
- Purpose: repeating Ground diffuse color; no normal/displacement/roughness maps loaded.

### textures/grass/grass_02.jpg

- Asset: Sparse Grass
- Source page: https://polyhaven.com/a/sparse_grass
- Creator: Amal Kumar
- License: CC0 1.0, https://polyhaven.com/license
- Original downloaded resolution / local resolution: 1024×1024 (official 1K version; asset library also offers higher resolutions).
- Modified: No resampling, recoloring, or other image edits.
- Download: https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/sparse_grass/sparse_grass_diff_1k.jpg
- Official and local MD5: `5d0aba796e1b5882555161c16b10ee9d`
- Local SHA-256: `ae94f2b34597b9108eefd88217f55eccaec6d6b382e858a478ee92df90e66617`
- Purpose: repeating Ground diffuse color; no normal/displacement/roughness maps loaded.

### textures/grass/grass_03.jpg

- Asset: Withered Grass
- Source page: https://polyhaven.com/a/withered_grass
- Creator: Charlotte Baglioni
- License: CC0 1.0, https://polyhaven.com/license
- Original downloaded resolution / local resolution: 1024×1024 (official 1K version; asset library also offers higher resolutions).
- Modified: No resampling, recoloring, or other image edits.
- Download: https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/withered_grass/withered_grass_diff_1k.jpg
- Official and local MD5: `a6e00946839a9ab1975457ae4a39823b`
- Local SHA-256: `8bebfb639ef74f651bc445526c46c845beee52a86d831848b82eb2bbbf2d98ee`
- Purpose: repeating Ground diffuse color; no normal/displacement/roughness maps loaded.


## Stage 3A — Leafless Tree

- 本地文件：`models/tree/3d_b2cde0e95ffc42e69389a8e2_1789761101592.glb`
- 标题：Stylized Gnarled Dead Tree
- 原始页面：https://www.summerengine.com/asset-store/stylized-gnarled-dead-tree-288dd856
- 作者：Texas Ritter
- 授权：页面明确标注 CC0；https://creativecommons.org/publicdomain/zero/1.0/
- 生成来源：页面明确标注 Made with text-to-3d，描述为无叶、扭曲枝干的独立枯树；AI 生成状态亦在页面元数据中标为 true。
- 下载／访问日期：2026-10-05
- 原格式：GLB（glTF 2.0），保留官方文件名，项目副本未修改。
- 公开下载地址：https://res.cloudinary.com/dol86wsz1/raw/upload/v1789761102/summer_3d/3d_b2cde0e95ffc42e69389a8e2_1789761101592.glb
- 实测大小：12,673,024 字节。
- 本地 SHA-256：`f5903cf5409f430b5335e9a1f6e1a4701841217ef633ae1d5c8899aaa2027728`
- 文件检查：GLB 含一个 mesh、一个源 material、位置／法线／UV 与一张内嵌 PNG，无外部 sidecar 引用。Assimp 导入后报告两个材质（含额外默认材质）；不能混同源文件与导入后统计。
- 本阶段仅使用几何／法线，内嵌材质纹理不渲染；统一棕色 Lambert 材质。

## 曲院风荷 · 第二轮实时样板

以下纹理按 [Poly Haven CC0](https://polyhaven.com/license) 使用。原图通道与校验值、实际重复尺度和重制方法见源码 `final/art/sources/quyuan/README.md`。

- Rob Tuytel 的 [Fine Grained Wood](https://polyhaven.com/a/fine_grained_wood) 用于木料对照、孔隙与纹理细节。
- Jenelle van Heerden 的 [Natural Walnut Veneer](https://polyhaven.com/a/natural_walnut_veneer) 用于沿构件走向的细纤维。
- Charlotte Baglioni 的 [Granite Tile 03](https://polyhaven.com/a/granite_tile_03) 用于踏步表层的矿物细节，[Chinese Cedar Bark](https://polyhaven.com/a/chinese_cedar_bark) 用于岸杉局部树皮的微表面。
- eye-candy.xyz 的 [Mud Forest](https://polyhaven.com/a/mud_forest) 用于两处树基的土壤。
- 迎薰阁东檐立体题字采用 [朱雀仿宋 0.212](https://github.com/TrionesType/zhuque/releases/tag/v0.212)。根据铸字厚度调整字重与字内留白，保留从右至左的「迎薰閣」。版权归Zhejiang JadeFoci Techonology Co. LTD 所有，许可见运行资源 `OFL-Zhuque.txt`。其余匾额及钟铭使用 [霞鹜文楷 Medium](https://github.com/lxgw/LxgwWenKai) 1.530，见 `OFL-WenKai.txt`。两者均按 SIL Open Font License 1.1 使用。
- 参考照片用于本地造型比对，未收入运行包。枝样、建筑网格、构件表面和光照采样由本工程制作。
