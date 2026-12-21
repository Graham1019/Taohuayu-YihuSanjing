#pragma once
#include "Model.hpp"
#include <array>

namespace wl {
// Full-window, free-flight bookmarks. The matching test poses in
// tools/studio/quyuan2/stations.txt can be shot by the earlier executable.
inline const std::array<View,20> quyuanViews={{
    {"quyuan-flight",{-1633.2f,8.25f,-878.15f},{-1655.48f,15.23f,-892.718f},59},
    {"quyuan-peak",{-1642.42f,21.85f,-883.96f},{-1655.48f,23.8f,-892.718f},40},
    {"quyuan-side",{-1650.42f,14.25f,-899.96f},{-1655.48f,17.6f,-892.718f},57},
    {"quyuan-back2",{-1660.02f,7.4f,-895.31f},{-1655.48f,9.2f,-892.718f},54},
    {"quyuan-frond",{-1651.334f,4.745f,-889.412f},{-1652.491f,4.813f,-890.146f},39},
    {"quyuan-blade-top",{-1652.782f,5.252f,-889.758f},{-1652.546f,4.921f,-890.157f},33},
    {"quyuan-root",{-1652.138f,2.13f,-890.28f},{-1655.58f,1.473f,-892.998f},36},
    {"quyuan-green-toward",{-1660.36f,13.71f,-895.13f},{-1661.68f,13.04f,-897.22f},53},
    {"quyuan-lee-rear",{-1669.17f,16.13f,-916.10f},{-1661.13f,18.51f,-911.82f},59},
    {"quyuan-lee-shore",{-1658.28f,1.52f,-912.99f},{-1661.23f,1.16f,-911.77f},43},
    {"quyuan-bay",{-1690.56f,2.85f,-890.43f},{-1694.89f,3.94f,-891.33f},54},
    {"quyuan-post",{-1693.14f,2.65f,-892.22f},{-1695.06f,2.4f,-891.50f},44},
    {"quyuan-step",{-1690.83f,2.33f,-892.724f},{-1693.56f,1.728f,-892.74f},43},
    {"quyuan-frame",{-1693.32f,3.27f,-891.77f},{-1695.33f,3.65f,-890.24f},48},
    {"quyuan-handle",{-1694.77f,3.132f,-890.795f},{-1695.25f,3.22f,-890.683f},29},
    {"quyuan-plaque",{-1692.4695027f,5.0290000f,-892.6080912f},{-1694.4378994f,5.0290000f,-892.9005200f},32},
    {"quyuan-eave",{-1690.85f,5.1f,-888.98f},{-1694.24f,5.486f,-891.68f},29},
    {"quyuan-tile",{-1690.604f,7.5f,-890.81f},{-1693.94f,6.204f,-891.442f},35},
    {"quyuan-row-over",{-1700,15,-890},{-1729.5f,19.5f,-908.5f},30},
    {"quyuan-hollow-right",{-1729.486f,1.481f,-905.977f},{-1728.825f,1.125f,-907.42f},36},
}};
inline int quyuanIndex(const std::string& id){
    if(id.rfind("quyuan-",0)==0)
        for(int i=0;i<int(quyuanViews.size());++i)if(id==quyuanViews[i].id)return i;
    return -1;
}
} // namespace wl
