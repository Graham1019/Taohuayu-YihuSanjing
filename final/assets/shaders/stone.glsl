// Local solid coordinates keep strata continuous around the side and back.
// These functions only supply material colour. All grooves, including their
// normals, silhouettes and cast shadows, are part of the indexed stone mesh.
float stoneHash(vec3 p) {
    p = fract(p * vec3(.1031,.1030,.0973));
    p += dot(p, p.yzx + 33.33);
    return fract((p.x + p.y)*p.z);
}

float stoneNoise(vec3 p) {
    vec3 a = floor(p);
    vec3 t = fract(p);
    t = t*t*(3.0-2.0*t);
    vec3 e = vec3(1,0,0);
    float b = mix(mix(stoneHash(a),stoneHash(a+e),t.x),
                  mix(stoneHash(a+e.yxz),stoneHash(a+e+e.yxz),t.x),t.y);
    a += e.yzx;
    float c = mix(mix(stoneHash(a),stoneHash(a+e),t.x),
                  mix(stoneHash(a+e.yxz),stoneHash(a+e+e.yxz),t.x),t.y);
    return mix(b,c,t.z);
}
float stoneBand(float dist,float width,float footprint) {
    float blur = max(.00035,.65*footprint);
    return (1.0-smoothstep(width-blur,width+blur,abs(dist)))*min(1.0,width/blur);
}
vec3 stoneColor(vec3 local, vec3 n, vec3 base, float depth, bool pigment) {
    // This inspection mode intentionally removes ALL markings. Every change
    // of brightness in a stroke comes from the actual illuminated surfaces.
    if (!pigment) return mix(base,vec3(.64,.635,.623),.74);
    vec3 p = local;
    mat3 skew = mat3(.00,.80,.60,-.80,.36,-.48,-.60,-.48,.64);
    vec3 q = skew*p;
    float pixel = max(length(dFdx(p)),length(dFdy(p)));
    float coarse = stoneNoise(q*2.55+vec3(1.7,.1,9.6));
    float mid = stoneNoise(skew*q*9.4);
    float fine = stoneNoise(q*37.0);
    float sand = stoneNoise(skew*q*121.+fine*.23);
    // A pair of independently oriented granular fields suppresses grid
    // directions. Filter out scales smaller than the fragment footprint.
    float grit = (stoneNoise(q*374.+mid*.83)-.5)*(1.-smoothstep(.001,.0055,pixel));
    float fleck = (stoneNoise(skew*(p.zxy+q.yxz)*813.)-.5)*(1.-smoothstep(.00043,.0026,pixel));
    float warp = .216*(coarse-.5)+.078*(mid-.5)+.025*(fine-.5)+.009*(sand-.5);
    float layer = p.x+.31*p.y-.235*p.z+warp;
    float left = layer+.272+.042*sin(6.4*p.y);
    float right = layer-1.03+.067*sin(2.8*p.y-.78);
    float wide = .014+.038*coarse*coarse;
    float vein = stoneBand(left,wide,pixel*1.5)*(.41+.59*mid)
              + stoneBand(right,.8*wide,pixel*1.5)*(.47+.53*fine);
    // Hairline companion veins split and rejoin along the inclusions.
    float fork = stoneBand(left+.108*mid-.011,.007,pixel*2.)
               + stoneBand(right+.154*coarse-.025,.005,pixel*1.6);
    float pencil = abs(fract(5.1*layer+.81*mid+.54*coarse)-.5);
    float cracks = abs(fract((p.x-.68*p.y+p.z*.36)*2.6+warp*3.8)-.5);
    float thread = stoneBand(pencil,.024,11.*pixel)*(.2+.8*sand)
                 + stoneBand(cracks,.018,6.*pixel)*smoothstep(.33,.77,mid);
    // The wall cuts through finer interleaved bedding. A separate, gently
    // warped tangent coordinate keeps these bands related but unequal.
    float fold = layer-.69*warp+.013*(sand-.5)+.10*(mid-.5)*(coarse-.5);
    float strata = stoneNoise(vec3(fold*36.,p.y*1.4,p.z*4.));
    float flakes = stoneNoise(vec3(fold*89.,p.y*3.4,p.z*9.));
    float seams = smoothstep(.40,.85,flakes)*smoothstep(.29,.79,strata);
    float weather = smoothstep(.22,.60,abs(p.x+.05)) + .45*(1.-smoothstep(.32,.78,p.y));

    float quartz = (.88*vein+.47*fork+.40*thread+.46*seams*(.6+weather))*(.48+.73*fine);
    vec3 rock = base+vec3(1.07,1,.92)*(.115*(coarse-.50)+.122*(mid-.5)
              + .121*(fine-.5)+.132*(sand-.50)+.165*grit+.178*fleck+.145*(strata-.5)+.049*(flakes-.5));
    rock = mix(rock,vec3(.85,.84,.79),min(1.0,quartz));
    float soil = 1.0-smoothstep(.025,.12+.22*mid+.057*fine,p.y);
    rock = mix(rock,vec3(.20,.20,.115)+.18*(mid-.3)+.08*grit,soil*.83);
    // The worn lip remains raw stone. Red oxide occupies recessed surfaces
    // only. It has no influence on visibility, normal or depth.
    float fill = smoothstep(.0002,.0025+.0016*fine,depth);
    vec3 vermilion = vec3(.769,.156,.108)+vec3(.12,.055,.04)*(mid-.5)
                    + vec3(.13,.067,.057)*(fine-.50)+.095*grit;
    return clamp(mix(rock,vermilion,fill),.02,.96);
}
