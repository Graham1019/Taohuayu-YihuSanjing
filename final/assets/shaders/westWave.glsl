// Ranges are in metres in the common lake frame. An inlet attenuates
// wind waves but does not cancel local impacts, oar strokes or rain.
float fishPool(vec2 p){return 1.-smoothstep(25.,85.,length(p-vec2(-901.,1361.)));}
float inletAt(vec2 p,float pond){
    float inner=max(pond,1.-smoothstep(170.,240.,length(p-vec2(-401.,354.))));
    inner=max(inner,1.-smoothstep(153.,310.,length(p-vec2(-1639.,-827.))));
    return max(inner,1.-smoothstep(35.,153.,length(p-vec2(-1367.,-673.))));
}
