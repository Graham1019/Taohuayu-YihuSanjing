// Also compiled as C++ in Wind.cpp. q is in (x,y,z,w) order.
// Velocity in m/s. Large coherent gusts travel through nearby crowns together.
vec3 worldWind(vec3 p, float t, vec3 hand) {
    float a = sin(1.31f*t - 0.64f*p.x + 0.43f*p.z + 0.27f*p.y);
    float b = cos(0.77f*t + 0.35f*p.x + 0.31f*p.z - 0.71f*p.y);
    return vec3(0.42f + 0.20f*a + 0.09f*b, 0.11f*b, -0.12f + 0.17f*b - 0.11f*a)
           + hand*(0.92f + 0.08f*a);
}

// Use the undeformed world position. Adjacent attachments and branch endpoints
// share the same displacement. The root stays anchored.
vec3 sway(vec3 p, float groundY, float phase, float t, vec3 hand) {
    float heightFactor = clamp((p.y-groundY)*0.24f, 0.0f, 1.0f);
    float wave = sin(2.13f*t + phase + 0.93f*p.x + 0.67f*p.z + 0.46f*p.y);
    vec3 v = worldWind(p, t, hand);
    float compliance = heightFactor*heightFactor*(0.020f + 0.003f*wave);
    return (v + vec3(0.63f*wave, -0.014f*dot(v,v), 0.45f*wave))*compliance;
}

float bloomProgress(float t, vec4 timing) {
    float x = clamp((t-timing.x)/max(timing.y, 0.001f), 0.0f, 1.0f);
    return x*x*(3.0f-2.0f*x);
}

// Product of a rotation about Y (petal index) and Z (opening angle).
vec4 petalRotation(float part, float progress, float seed) {
    float variation = sin(2.3999632f*part + 6.2831853f*seed);
    float azimuth = 0.62831853f*part + 0.030f*variation;
    float fold = mix(0.69f + 0.025f*variation, 0.055f + 0.061f*variation, progress);
    float sy = sin(azimuth), cy = cos(azimuth), sz = sin(fold), cz = cos(fold);
    return vec4(sy*sz, sy*cz, cy*sz, cy*cz);
}
