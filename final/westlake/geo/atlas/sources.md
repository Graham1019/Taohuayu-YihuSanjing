# 西湖十景地理依据

本页与 [参考登记](PhotoReference.csv)、[锚点来源](GeoAnchor.csv)、[数据许可](NOTICE.md) 同读。2026 年 12 月 18 日按杭州当地日期整理。来源中“未核”表示没有把作者、日期或许可从网址推断出来。

## 坐标与底图

- [西湖文化景观](https://whc.unesco.org/en/list/1334/) 和 [UNESCO 地图目录](https://whc.unesco.org/en/list/1334/maps/) 提供遗产单元背景。[2011 地图](https://whc.unesco.org/document/115494) 与 [2023 地图说明](https://whc.unesco.org/en/documents/200246) 保留为查阅入口。本地提取原 PDF 遇到拒绝访问，未用于像素配准。代表坐标不进入场景。
- 主底图为 [OpenStreetMap 西湖关系 2308774](https://www.openstreetmap.org/relation/2308774) 和周边公开矢量。根据成员线闭合环与嵌套关系处理湖中岛、岛内水面及岛心陆地。湖心亭岛、阮公墩和小瀛洲的外环来自 [4337963](https://www.openstreetmap.org/way/4337963)、[4337964](https://www.openstreetmap.org/way/4337964)、[4335999](https://www.openstreetmap.org/way/4335999)。每个实体行均列原始对象链接。地名点、建筑轮廓与拍摄者位置分开。
- [Copernicus DEM GLO-30](https://doi.org/10.5270/ESA-c5d3d65) 为 N30 E120 的数字表面模型，采用 EGM2008 高程。水面常值 7.5 m 用作局部归一化基准。高层、树冠可进入栅格。未经校正的 DSM 高程在 GeoAnchor.csv 单列，不直接当作地面或楼顶。
- [杭州园林文物资料](https://z.hangzhou.com.cn/2021/syjy/content/content_8149418.html)、[十景图集](https://ywhz.hangzhou.com.cn/hssj/content/content_6220007.htm)、[The World of Chinese](https://www.theworldofchinese.com/2017/04/top-10-scenes-of-west-lake/) 用于读图。D/O/T 编号严格沿用随附图片 CSV，P 编号沿用参考索引，S 编号为本次城市与山顶补证。同景不同网站未自动计为独立摄影作品。

## 十景交叉核对

| 景目 | 可复查依据 | 取舍与仍待验证处 |
|---|---|---|
| 苏堤春晓 | [申遗资料](https://z.hangzhou.com.cn/011xhsy/content/2011-06/21/content_3772923.htm)、[六桥分图和尺寸](https://www.thepaper.cn/newsDetail_forward_19443734)、[望柱近照](https://hznews.hangzhou.com.cn/wghz/content/2019-03/15/content_7162087.htm)、D04 | 从南往北依次映波、锁澜、望山、压堤、东浦、跨虹。公开总长与道路中轴端点口径不同，保留实算差值。碑位以压堤桥南约 21 m 和西缘校对。|
| 曲院风荷 | [杭州文保](https://wbdl.hzwbzx.cn/house?id=113)、[申遗资料](https://z.hangzhou.com.cn/011xhsy/content/2011-06/21/content_3772927.htm)、[导览](https://apiv4.cst123.cn/cst/news/shareDetail?id=395214228333527040)、D02 | 跨虹桥西北、苏堤北端以西约 22 m 推定御碑，和大公园范围分离。金沙堤玉带桥依申遗资料为三跨梁柱式石桥。迎薰阁为候选识别，短拱桥位据岛岸和实拍推定。|
| 平湖秋月 | [临湖平台](https://www.openstreetmap.org/way/1470146570)、D10、O03、[P10](https://commons.wikimedia.org/wiki/File:西湖十景-平湖秋月.jpg) | 架空平台以水面托底。名点与建筑局部模型定位分别记录，御碑与月波亭放在两侧桥头，不能当实测。|
| 断桥残雪 | [白堤和断桥尺寸](https://z.hangzhou.com.cn/011xhsy/content/2011-06/21/content_3773072.htm)、[锦带桥引坡](https://hznews.hangzhou.com.cn/chengshi/content/2013-09/15/content_4893927.htm)、[锦带桥桥体](https://www.china-qiao.com/ql15/hz_ql/hzvql094.htm)、[西泠桥](https://hwyst.hangzhou.com.cn/wjym/hlwj/content/2019-09/19/content_7270128.htm)、[P05](https://www.news.cn/photo/2022-02/07/c_1128338753_5.htm) | 区别整段、拱身与净跨。T04 北岸视角验证断桥。1526 与西泠桥旁慕才亭及保俶塔较为吻合，详见校准表。|
| 柳浪闻莺 | [申遗资料](https://z.hangzhou.com.cn/011xhsy/content/2011-06/21/content_3773102.htm)、[园界](https://www.openstreetmap.org/relation/13132005)、[P02](https://tidenews.com.cn/short_news.html?id=69dda491228b10000111b25d)、O05、T05 | 钱王祠北池东北约 60 m 结合标识点推定御碑，柳荫道、门楼和园区中心各自保存。路宽和听鸟机位为设计值。|
| 花港观鱼 | [申遗资料](https://z.hangzhou.com.cn/011xhsy/content/2011-06/21/content_3773098.htm)、[红鱼池](https://www.openstreetmap.org/relation/2134798)、D05、T06 | 申遗文字给出映波桥西北约 197 m，东口名点距桥中心 201.5 m。碑位采用东口近似，观鱼视点单设在池边。|
| 雷峰夕照 | [塔基轮廓](https://www.openstreetmap.org/way/229726934)、[夕影亭](https://www.openstreetmap.org/node/4427428615)、D03、O07、T07 | 按八边形塔基重心，校对长桥、夕影亭、半岛与塔尖次序。塔西碑亭尚无独立精测。|
| 双峰插云 | [洪春桥](https://wbdl.hzwbzx.cn/house?id=122)、[湖心亭视向及两峰高程](https://hznews.hangzhou.com.cn/chengshi/content/2018-10/17/content_7082131_0.htm)、[另一高程记录](https://hznews.hangzhou.com.cn/chengshi/content/2017-06/21/content_6583498.htm)、[山顶航拍与历史塔高](https://www.sohu.com/a/592588183_349109)、T08 | 取北 313、南 257 m，另一记载为 313.7 和 257.2 m。山顶主塔参考历史 75 m 铁塔，近旁两塔高度、间隔及屋顶为远景概括。未复原已消失的两座古塔。|
| 南屏晚钟 | [净慈寺范围](https://www.openstreetmap.org/way/445291616)、[钟楼](https://www.openstreetmap.org/way/676314612)、[P03](https://commons.wikimedia.org/wiki/File:净慈寺钟楼.jpg)、[P04](https://commons.wikimedia.org/wiki/File:净慈寺钟楼铜钟.jpg)、D09 | 分开钟楼、山门、山脊与听钟位，殿间地坪高差依据建筑关系整坡。|
| 三潭印月 | [三塔间距](https://z.hangzhou.com.cn/011xhsy/content/2011-06/21/content_3773112.htm)、[P06 新华社航拍](https://www.xinhuanet.com/politics/2018-11/01/c_1123649510_2.htm)、[P07 湖面](https://commons.wikimedia.org/wiki/File:Three_Pools_Mirroring_the_Moon_20150623_150740.jpg)、D06–D08、O10、T10 | 三座塔各用自身轮廓重心。公开约 62 m 间距与实算有差异，保留原位置，采用绕行航线。未以摄影 GPS 代替塔位。|

## 曲院风荷的楼阁与园界

用户实拍 1566 和 1575 从近似同一方向观察双层红阁。原片右起匾额近似“迎薰閣”。[杭州新闻的曲院导览](https://apiv4.cst123.cn/cst/news/shareDetail?id=395214228333527040)（2019-12-27，陈栋撰文、叶丛制图）和[杭州网的曲院记述](https://ori.hangzhou.com.cn/ornews/content/2012-08/13/content_4333878.htm)可解释楼、桥、荷池的关系。楼名仍列为候选。[园界](https://www.openstreetmap.org/way/975710351)与苏堤旁的御碑均另行登记。

将[新华社 2023 年翁忻旸的航拍](https://www.news.cn/foto/20230612/df1ea1517733427495bbe9e02aca4b8b/c.html)同[2019 年黄宗治的一组照片](https://www.xinhuanet.com/english/2019-07/22/c_138248338.htm)、[2018 年的折桥俯视](https://www.xinhuanet.com/english/2018-08/14/c_137389982.htm)、[正射影像](https://services.arcgisonline.com/ArcGIS/rest/services/World_Imagery/MapServer)及两焦段视线合看，红阁坐在约 7 米见方的白台上。阁南能看到连续水面，阁东有低屋和茶台。1575 中与阁相叠的是[东短拱](https://www.openstreetmap.org/way/51714392)。沿岸另有[西短拱](https://www.openstreetmap.org/way/51714399)，两拱同时出现在 1558 左缘。旧候选[未具名建筑](https://www.openstreetmap.org/way/975869949)仅有 building=yes 标记，距模型台心约 16.30 米，保留在 unnamed_949 对照层中。

从[九曲桥](https://www.openstreetmap.org/way/51714396)向西北偏西看，红阁和东短拱分别在约 191 和 142 米外。只计 350 米外的工程地形，望阁方向山脊仰角约 3.28°。反过来从阁东茶台看，T02 中东拱栏柱后露出的白山面属于九曲桥南段歇山亭这一解释，与正脊、檐角、桥栏及约略水线相符。亭位取自折桥最南端沿线 24.75 米处。两座小拱东西分布，均沿各自桥段接岸。

这组关系仍属推定。楼背面、各阶标高和植物位置未现场量测，旅行照片无可靠经纬度，原图裁切和导出缩放亦不明。两焦段共享眼点、另一机位的缩放假设和 T02 十二个读点都可复核。照片只供观察，程序没有使用照片或影像瓦片作纹理。

## 城市与实拍限制

[杭州城市高度演变](https://hznews.hangzhou.com.cn/chengshi/content/2023-05/13/content_8533149.htm)、[杭州政协资料](https://www.hzzx.gov.cn/cshz/content/2023-05/30/content_8545295.htm)、[杭州来福士双塔](https://www.capitaland.com/cn/zh/shop/malls-listing/rafflescityhangzhou-copy.html)、S01–S03 和楼体 OSM 标签用于临湖低、远处高的层次。城市轮廓按投影矩形、层数、历史高度记录与设计高度混合，地面和屋顶简化。City.csv 的 document 类包括采用文献或手选公开标注的标志楼轮廓，[财富金融中心主楼](https://www.openstreetmap.org/way/626835682) 和 [副楼](https://www.openstreetmap.org/way/626835683) 沿用公开高度。该远景不表示法定限高分区或完整的现状建筑档案。

用户的 30 张原片只登记相对文件名、画面和镜头元数据。1388 的风车让[太子湾](https://hwyst.hangzhou.com.cn/wjym/wmhjy/content/2017-03/17/content_6493964.htm)成为候选，不能据此把 12 月 4 日所有照片定位到花港。花港西池的红枫视点借用其秋色，用途为美术参照。1591 岳王庙门额不用于定位净慈寺。1595、1603 依据桥亭、三跨和远山辨认为玉带桥，1601、1604 依据同岸桥洞和楼体辨认为常宅。四幅照片的机位均是推算。

### 岳湖双向与山巅借景

- [杭州网对常宅跨虹桥照片方位的辨析](https://hznews.hangzhou.com.cn/wghz/content/2017-08/08/content_6622360.htm)可排除反向翻印。w975869994、w975869993 均无名，取作为主楼和北翼的定位参照，外立面依据两张用户原片。对岸舞台参考[工程报道](https://hznews.hangzhou.com.cn/chengshi/content/2016-09/08/content_6290019.htm)、[航线记述](https://zjnews.zjol.com.cn/zjnews/202110/t20211019_23239332.shtml)和正射影像。西岸栈道是独立折线，不属水下升降台轮廓。
- [申遗资料](https://z.hangzhou.com.cn/011xhsy/content/2011-06/21/content_3772927.htm)给出玉带桥的三孔梁柱结构、重檐歇山亭和金沙堤水系。[玉带晴虹条目](https://baike.baidu.com/item/玉带晴虹)作为 32 米与 9.4 米等比例的二手旁证。外观和开孔以建模尺度表示，缺少精测尺寸。
- [玉皇山福星观资料](https://www.hztyzx.org.cn/article/7801.html)用于判断三进格局。[九曜山游记和实拍](https://www.sohu.com/a/511021957_121124399)提供茶楼和南向亭的可见关系。山路、各殿面阔与屋架属复原设计，照片中远峰楼宇仍有辨识误差。详见 PhotoReference.csv 的 Y01 至 Y08。

第三方照片只提供页面与出处，未分发照片、抓取图块或其贴图。阅读来源页需联网。若另作传播须自行核对每张照片的权利说明，包括 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) 与 [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/)。地理数据另见 [NOTICE.md](NOTICE.md)。
