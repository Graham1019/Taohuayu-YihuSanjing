# 细纹木材对照片

Rob Tuytel 制作的 [Fine Grained Wood](https://polyhaven.com/a/fine_grained_wood) 由 Poly Haven 按 [CC0](https://polyhaven.com/license) 提供。本地保留该资产的三份 1K PNG，文件 SHA-256 由上级目录的 `carve.py` 校验。项目其它图形素材与本地实拍照片各自的权利不随这一许可改变。

[资产元数据](https://api.polyhaven.com/info/fine_grained_wood) 给出的重复宽度为 600 毫米。原始底色按 sRGB 读取，OpenGL 法线与粗糙度按线性数据读取。Blender 材料板左上为原图，第二块是旋转至木纤维沿 U 向的改编。改编版同时旋转法线 XY 分量，取底色的线性亮度相对均值，2×2 面积平均至 512 像素。引擎保留的是这些相对明度、法线和粗糙度数据，颜色由木料底色决定。成品材质叠加部分纤维与表面细节，保留保护涂层自己的粗糙度。

- [底色 PNG](https://dl.polyhaven.org/file/ph-assets/Textures/png/1k/fine_grained_wood/fine_grained_wood_col_1k.png)
- [切线空间法线 PNG](https://dl.polyhaven.org/file/ph-assets/Textures/png/1k/fine_grained_wood/fine_grained_wood_nor_gl_1k.png)
- [粗糙度 PNG](https://dl.polyhaven.org/file/ph-assets/Textures/png/1k/fine_grained_wood/fine_grained_wood_rough_1k.png)

这个样片用来核验方向、材质响应和有效尺度，未据此认定迎薰阁木种。
