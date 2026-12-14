#version 330 core
in vec3 ray;
uniform sampler2D panorama;
uniform vec3 sun;
out vec4 color;
void main(){
    vec3 r=normalize(ray);
    vec2 uv=vec2(atan(r.z,r.x)*.15915494+.37,acos(clamp(r.y,-1.,1.))*.31830989);
    vec3 sky=textureLod(panorama,uv,1.6).rgb;
    sky=mix(vec3(.86,.90,.92),sky*vec3(1.07,1.13,1.17),smoothstep(-.09,.46,r.y));
    sky+=vec3(1.,.79,.5)*.23*pow(max(dot(r,sun),0.),8.);
    color=vec4(sky,1.);
}
