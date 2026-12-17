// Surveyed centres are immutable. These optical stations vary the framing instead.
Frame readingRoom(){return Frame({-342.56f,-1039.71f},{1,-1});}
Frame courtyard(){return Frame({-70.55f,1484.96f},{.992f,-.126f});}
Frame courttower(){return Frame(anchor("bell"),courtyard().u);}
Frame imprint(){return Frame(anchor("woxin"),{.858f,.514f});}
Frame willowGate(){return Frame({810.5f,354.8f},{.135f,.991f});}
Frame broken(){return Frame(anchor("duan"),spans[7].axis);}
float baseHeight(vec2 p){return std::max(1.05f,ground(p));}

void cameras(Model& m){
    // O01, T01. On the crown and on the avenue leading towards the Yadi spring.
    Frame su(anchor("yadi"),spans[3].axis);
    view(m,"sudi",su(-117,2.66f,.12f),su(-15,3.38f,0),24);
    view(m,"sudi-walk",su(-28,2.68f,0),su(0,5.24f,.1f),45);
    // 《迎薰阁》 and the fan of bridge decks in the lotus pond, T02, IMG 1566 / 1575.
    view(m,"quyuan",{-1706.8f,2.2f,-807.8f},{-1689.2f,5.5f,-901.2f},15);
    view(m,"quyuan-walk",{-1709.5f,2.58f,-881.3f},{-1688,3.66f,-901.6f},43);
    view(m,"quyuan-lotus",{-1698.8f,1.21f,-867.4f},{-1690,3.46f,-896},40);
    view(m,"yudai",{-1430,2.38f,-882},{-1347.5f,8,-579},8.5f);
    // O03. Southeast terrace, southern viewing gallery and eastern gable.
    auto ph=readingRoom();
    view(m,"pinghu",ph(46,2.18f,11.5f),ph(0,4.93f,6.4f),26.5f);
    view(m,"pinghu-walk",ph(0,2.72f,9.4f),ph(0,1.98f,12),45);
    view(m,"pinghu-windows",ph(.35f,2.79f,1.65f),ph(0,2,11),63);
    auto dq=broken();
    view(m,"duanqiao",{99,2.52f,-1864.62f},{207,2.64f,-1794.47f},47);
    view(m,"duanqiao-walk",dq(15,5.4f,1),dq(-38,2.94f,0),41);
    view(m,"duanqiao-arch",dq(4.4f,1.31f,-18),dq(0,2.1f,0),33);
    // IMG 1526. 79 mm on APS-C. The upstream arch, Mucai and Baochu are collinear in projection.
    view(m,"xiling",{-1273,2.11f,-750},{-1060,10.52f,-988},9.1f);
    auto li=willowGate();
    view(m,"liulang",{573,2.48f,376},{546.7f,2.22f,345.3f},24);
    view(m,"liulang-walk",li(0,baseHeight(li(0,-15))+1.59f,-15),li(0,4.38f,0),39);
    // T06. The viewer can reach the western edge of the waterside terrace.
    view(m,"huagang",{-878.3f,1.44f,1350.4f},{-875.46f,.98f,1358.8f},49);
    view(m,"huagang-walk",{-871.24f,2.61f,1355.38f},{-878,.35f,1357},44);
    view(m,"huagang-fish",{-874.4f,2.56f,1355.3f},{-877.7f,0,1356.8f},37);
    // O07. The two towers retain a height difference of nearly one hundred metres.
    auto lf=anchor("leifeng");
    view(m,"leifeng",{533.1f,2.16f,1084.2f},{481,3.2f,1067.9f},54);
    view(m,"leifeng-walk",at(lf+south*34.f,41.6f),at(lf,66),75);
    view(m,"leifeng-balcony",at(lf-south*9.72f,84.45f),at({-430,-182},2),51);
    view(m,"shuangfeng",{-460,1.56f,-130},{-3222,56,1042},37);
    auto h=anchor("hongchun");
    view(m,"shuangfeng-walk",at(h+vec2(-1,8),baseHeight(h+vec2(-1,8))+1.6f),at(h,baseHeight(h)+1.93f),42);
    auto jc=courtyard(),bell=courttower();
    view(m,"jingci",jc(-1.5f,6.7f,-37),jc(0,10.24f,-8),38);
    view(m,"jingci-walk",bell(15,6.65f,-4.58f),bell(0,11.56f,0),50);
    view(m,"jingci-bell",bell(1.4f,11.93f,-3.15f),bell(0,12.88f,0),60);
    // O10, T10. A waterline view, a framed aperture and a second island path.
    auto wx=imprint();
    auto west=anchor("west");
    view(m,"santan",at(west+vec2(-7.45f,-2.42f),1.15f),at(west+vec2(.38f,3.26f),1.51f),34);
    view(m,"santan-walk",wx(0,2.73f,-4.55f),wx(0,2.61f,22),43);
    view(m,"santan-west",at(west+vec2(-3.6f,5.66f),.84f),at(west,1.27f),30);
    view(m,"santan-pond",{-403.4f,2.68f,322.86f},{-378,2.57f,352},48);
}
