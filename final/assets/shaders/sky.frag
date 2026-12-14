#version 330 core
in vec3 ray;
uniform sampler2D panorama;
uniform vec3 sun;
out vec4 color;
void main(){
    vec3 r=normalize(ray);
    vec2 uv=vec2(atan(r.z,r.x)*.15915494+.23,acos(clamp(r.y*.68,-1.,1.))*.31830989);
    vec3 sky=textureLod(panorama,uv,1.6).rgb;
    sky=mix(vec3(.99,.922,.85),sky*vec3(1.11,1.17,1.17),smoothstep(-.03,.54,r.y));
    sky+=vec3(.18,.12,.08)*pow(1.-abs(r.y),3.);
    sky+=vec3(1.,.79,.5)*.23*pow(max(dot(r,sun),0.),8.);
    color=vec4(sky,1.);
}
