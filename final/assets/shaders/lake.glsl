// Shared with Lake.cpp. k is in radians/metre. The time terms approximate
// gravity wave dispersion. Separate directions keep the handedness continuous.
vec3 lakeSwell(vec2 p, vec2 k, float phase, float amplitude) {
    float a = dot(k,p) - phase;
    return vec3(amplitude*sin(a), (amplitude*cos(a))*k);
}
vec3 lakeWave(vec2 p, float t, vec3 hand) {
    // Gusts add directional components without rotating an existing wave
    // about the origin. Bound at |hand|<=9: |eta| < 16.3 mm.
    float gust = min(1.0f, length(hand)*0.11111111f);
    vec3 longWave = lakeSwell(p,vec2(1.38f,0.59f),2.36f*t,0.0051f)
                  + lakeSwell(p,vec2(-0.83f,2.15f),3.23f*t+1.7f,0.0027f);
    vec3 windWave = lakeSwell(p,vec2(3.55f,-1.83f),4.20f*t,0.00125f+0.00023f*hand.x)
                  + lakeSwell(p,vec2(1.92f,4.12f),4.55f*t+0.7f,0.00082f+0.00019f*hand.z);
    return (1.0f+0.33f*gust)*longWave + windWave;
}
float lakeHeight(vec2 p, float t, vec3 hand) {
    return lakeWave(p,t,hand).x;
}
vec3 lakeNormal(vec2 p, float t, vec3 hand) {
    vec3 h = lakeWave(p,t,hand);
    return normalize(vec3(-h.y,1.0f,-h.z));
}
// Finite wave packet travelling out from a single disturbance. Skip expensive
// work outside the packet. Add this to the normal XZ, then renormalize.
vec2 lakeRing(vec2 p, vec4 ring) {
    vec2 v = p-vec2(ring.x,ring.y);
    float d2 = dot(v,v);
    float age = ring.z;
    float radius = age*0.73f;
    float edge = radius+0.055f;
    if (d2>edge*edge || d2<0.000001f || age>=1.85f) return vec2(0.0f);
    float d = sqrt(d2);
    float lag = radius-d;
    if (lag>0.35f) return vec2(0.0f);
    float wave = cos(50.0f*lag+1.2f) * exp(-6.9f*max(0.0f,lag));
    float band = smoothstep(-0.055f,0.02f,lag)*(1.0f-smoothstep(0.23f,0.35f,lag));
    float decay = (1.0f-smoothstep(0.22f,1.85f,age))/(1.0f+2.1f*age);
    return v*(wave*band*decay*ring.w*smoothstep(0.0f,0.05f,age)/d);
}
