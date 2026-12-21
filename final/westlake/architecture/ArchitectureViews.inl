// Surveyed centres are immutable. These optical stations vary the framing instead.
Frame readingRoom(){return Frame({-342.56f,-1039.71f},{1,-1});}
Frame courtyard(){return Frame({-70.55f,1484.96f},templeEast);}
Frame courttower(){return Frame(anchor("bell"),courtyard().u);}
Frame imprint(){return Frame(anchor("woxin"),{.836f,.5487f});}
Frame willowGate(){return Frame({810.5f,354.8f},{.135f,.991f});}
Frame broken(){return Frame(anchor("duan"),spans[7].axis);}
Frame lotusIslet(){return Frame({-1697.8f,-893.4f},{.998f,.058f});}
Frame lotusPavilion(){return Frame(lotusIslet().p,{.98915f,.14695f});}
Frame lotusFront(){return Frame({-1653.4306f,-871.7632f},{7.1995f,36.5472f});}
Frame lotusRear(){return Frame({-1764.4691f,-881.277f},{2.903f,16.76f});}
float baseHeight(vec2 p){return std::max(1.05f,ground(p));}

void cameras(Model& m){
    // O01, T01. On the crown and on the avenue leading towards the Yadi spring.
    Frame su(anchor("yadi"),spans[3].axis);
    view(m,"sudi",su(-117,2.66f,.12f),su(-15,3.38f,0),24);
    view(m,"sudi-walk",su(-28,2.68f,0),su(0,5.24f,.1f),45);
    // 《迎薰阁》 and the fan of bridge decks in the lotus pond, T02, IMG 1566 / 1575.
    view(m,"quyuan",{-1529.1017f,2.63f,-803.4078f},{-1650.1494f,11.23f,-877.4186f},13.747f);
    view(m,"quyuan-walk",lotusIslet()(13.16f,2.79f,1.88f),lotusIslet()(0,5.57f,0),51);
    view(m,"quyuan-lotus",{-1682.67237f,2.47059f,-888.09684f},{-1654.22571f,3.21499f,-870.41475f},9.7982f);
    view(m,"yudai",{-1430,2.38f,-882},{-1347.5f,8,-579},8.5f);
    // O03. Southeast terrace, southern viewing gallery and eastern gable.
    auto ph=readingRoom();
    view(m,"pinghu",ph(95,2.10f,2.91f),ph(0,8.59f,9.86f),16.75f);
    view(m,"pinghu-walk",ph(0,2.72f,9.4f),ph(7,2.20f,9.4f),52);
    view(m,"pinghu-windows",ph(.35f,2.79f,1.65f),ph(0,2,11),63);
    view(m,"pinghu-fret",ph(-9.108f,2.554f,-7),ph(7,2.91f,-7),57.6f);
    auto dq=broken();
    view(m,"duanqiao",{99,2.52f,-1864.62f},{207,2.64f,-1794.47f},47);
    view(m,"duanqiao-walk",dq(15,4.986f,1),dq(-38,2.94f,0),41);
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
    view(m,"leifeng",{525.1f,2.723f,1103.5f},{488.93f,3.974f,1086.422f},62);
    view(m,"leifeng-walk",at(lf+south*34.f+east*1.39f,41.77f),at(lf+south*27.52f,44.236f),65);
    view(m,"leifeng-overview",{84,131,1292},at(lf,70),48);
    view(m,"leifeng-gallery",{14,68,1258},at(lf,70),52);
    view(m,"leifeng-balcony",at(lf-south*9.22f,84.45f),at({-430,-182},2),51);
    // Two candidate skyline features in T08. Adjust the optical station, not the peaks.
    view(m,"shuangfeng",{-462.07818f,2.19f,-129.36803f},{-475.66837f,.14592f,-123.01927f},47.98f);
    view(m,"shuangfeng-ridge",{-485,1.95f,-131},{-3222,57,1042},34);
    view(m,"sudi-arch",{-1190,2.45f,-144},{-1120.5f,3,-152.55f},15);
    view(m,"leifeng-roof",{69,79,1284},at(lf,74.5f),54);
    view(m,"quyuan-fir",{-1496.59125f,2.63f,-836.45f},{-1647.42106f,3.0768054f,-889.83884f},26.97064f);
    view(m,"santan-circle",{-460.77f,2.98f,544.43f},{-475.53f,3.75f,566.92f},52);
    view(m,"pinghu-rain",{-330.01f,1.50f,-1031.68f},{-336.4f,1.88f,-1037.51f},58);
    view(m,"jingci-rain",{-73.85f,6.424f,1457.04f},{-72,8.96f,1477.02f},57);
    view(m,"pinghu-maple",{-337.2f,2.73f,-1039},{-328,3.1f,-1035},55);
    auto h=anchor("hongchun");
    view(m,"shuangfeng-walk",at(h+vec2(-1,8),baseHeight(h+vec2(-1,8))+1.6f),at(h,baseHeight(h)+1.93f),42);
    auto jc=courtyard(),bell=courttower();
    view(m,"jingci",jc(-3.76f,6.24f,-34.47f),jc(0,12.733f,-8),41.55f);
    view(m,"jingci-walk",bell(15,6.65f,-4.58f),bell(0,11.56f,0),50);
    view(m,"jingci-hall",jc(1.13f,6.812f,23.446f),jc(2.79f,16.646f,58),44);
    view(m,"jingci-aerial",{-167,108,1356},{-71,25,1560},43);
    view(m,"jingci-bell",bell(1.4f,11.93f,-3.15f),bell(0,12.88f,0),60);
    view(m,"jingci-strike",bell(2.41f,11.87f,-3.35f),bell(1.05f,12.529f,0),53);
    // O10, T10. A waterline view, a framed aperture and a second island path.
    auto wx=imprint();
    auto west=anchor("west");
    view(m,"santan",at(west+vec2(-6.701f,-1.301f),1.032f),at(west+vec2(1.954f,3.543f),2.306f),40.135f);
    view(m,"santan-walk",wx(0,2.597f,-4.91f),wx(0,3.718f,22),54);
    view(m,"santan-west",at(west+vec2(-3.6f,5.66f),.84f),at(west,1.27f),30);
    view(m,"santan-pond",{-398.61f,2.65f,325.17f},{-379,2.613f,351},49);
}
