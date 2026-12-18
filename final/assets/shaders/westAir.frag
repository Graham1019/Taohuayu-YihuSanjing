#version 330 core
// Integrate short-range single scattering against the real wind-deformed
// shadow casters. All coordinates relative to the eye. Long-range aerial
// perspective is handled separately by the surface and water shaders.
#include "atmosphere.glsl"
#include "sunprint.glsl"
in vec2 st;
out vec4 fog;
uniform vec3 along,across,above;
uniform float nearClip,farClip;
uniform sampler2D zBuffer;
void main(){
    vec2 uv=st*2.-1.;
    vec3 view=along+across*uv.x+above*uv.y;
    float z=texture(zBuffer,st).r;
    float depth=nearClip*farClip/max(nearClip,farClip*(1.-z)+nearClip*z);
    float extent=min(72.,depth*length(view));
    view=normalize(view);
    float jitter=fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711,.005838))));
    float amount=0.;
    float factor=1./(economy?12.:26.);
    vec3 nearBase=(sunlight*vec4(eye-shadowOrigin,1.)).xyz*.5+.5;
    vec3 farBase=(distantLight*vec4(eye-distantOrigin,1.)).xyz*.5+.5;
    vec3 nearStep=(sunlight*vec4(view,0.)).xyz*.5;
    vec3 farStep=(distantLight*vec4(view,0.)).xyz*.5;
    for(int i=0;i<26;i++){
        if(economy&&i==12)break;
        float t=(float(i)+jitter)*factor;
        // Concentrate samples near the eye, maintaining the path Jacobian.
        float s=extent*t*(.48+.52*t);
        vec3 close=nearBase+s*nearStep,outer=farBase+s*farStep;
        float weight=exp(-s*.0242-max(0.,eye.y+s*view.y-1.4)*.108);
        float nearEdge=max(abs(close.x-.5),abs(close.y-.5));
        float lighting;
        if(nearEdge<.485&&abs(close.z-.5)<.5)
            lighting=texture(shadowMap,close);
        else lighting=texture(distantShadow,outer);
        amount+=weight*highland(eye+s*view)*lighting*(.48+1.04*t);
    }
    float phase=.412+.514*max(0.,dot(view,sun))+2.227*pow(max(0.,dot(view,sun)),6.);
    float density=.000366+.000924*hours.w+.00038*hours.y+.00073*climate.y+.00022*climate.x;
    float tau=factor*extent*density*phase*amount;
    fog=vec4(solar*tau*(1.-.61*night)*min(1.56,haze),min(depth,72.));
}
