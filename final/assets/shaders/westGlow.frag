#version 330 core
// Low-pass bright radiance before shrinking it. The filter is applied
// to individual taps so a fine lamp crossing a pixel boundary cannot turn
// a whole footprint on and off.
in vec2 st;
layout(location=0) out vec4 color;
uniform sampler2D behind,mirror;
uniform int stepIndex;
void main(){
    if(stepIndex==0){
        vec2 px=1./vec2(textureSize(behind,0));
        vec3 sum=vec3(0.);
        for(int j=0;j<4;j++)for(int i=0;i<4;i++){
            vec3 c=clamp(texture(behind,st+(vec2(i,j)-1.5)*px).rgb,vec3(0.),vec3(7.2));
            sum+=c*smoothstep(.229,1.086,max(c.r,max(c.g,c.b)));
        }
        color=vec4(sum/16.,1.);
        return;
    }
    // Normalized 19-tap Gaussian, sigma 2.58 texels. Store each
    // adjacent pair in one linearly interpolated lookup.
    vec2 axis=(stepIndex==1?vec2(1.,0.):vec2(0.,1.))/vec2(textureSize(mirror,0));
    vec3 sum=texture(mirror,st).rgb*0.15466147;
    sum+=0.25799260*(texture(mirror,st+axis*1.443900).rgb+texture(mirror,st-axis*1.443900).rgb);
    sum+=0.12516194*(texture(mirror,st+axis*3.371495).rgb+texture(mirror,st-axis*3.371495).rgb);
    sum+=0.03400052*(texture(mirror,st+axis*5.304434).rgb+texture(mirror,st-axis*5.304434).rgb);
    sum+=0.00516185*(texture(mirror,st+axis*7.244764).rgb+texture(mirror,st-axis*7.244764).rgb);
    sum+=0.00035235*(texture(mirror,st+axis*9.000000).rgb+texture(mirror,st-axis*9.000000).rgb);
    if(stepIndex==2)sum=mix(sum,texture(behind,st).rgb,.188);
    color=vec4(sum,1.);
}
