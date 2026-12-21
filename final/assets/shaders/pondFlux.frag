#version 330 core
flat in vec3 rayWeight;
flat in vec2 arrival;
layout(location=0)out vec4 irradiance;
void main(){
    // A cardinal cubic spread. Its translations on the integer grid
    // sum to one, even as the centroid crosses the next pixel.
    vec2 d=abs(gl_FragCoord.xy-arrival);
    vec2 b=max(2.-d,vec2(0)),a=max(1.-d,vec2(0));
    vec2 w=b*b*b-4.*a*a*a;
    irradiance=vec4(rayWeight*(w.x*w.y/36.),0.);
}
