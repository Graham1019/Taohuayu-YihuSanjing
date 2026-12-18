// Four caps and the bare curved chair share the same measured frame.
// Each seat can be inspected up close, including those behind the first row.
void beishanSeat(Site& h,Frame a,float y){
    Site seat(h.world);
    appendStudio(h.world,seat.m,"lakeside/beishan-m",at(a.p,y),a.u);
    appendStudio(h.world,seat.d,"lakeside/beishan-d",at(a.p,y),a.u);
    seat.finish(1044,254,38,19,"beishan.seat");
    h.wall(a(-.786f,0),a(.786f,0),.237f,y,y+.779f);
}
