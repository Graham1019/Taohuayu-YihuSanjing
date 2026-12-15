#version 330 core
in vec2 st;
out vec4 color;
uniform sampler2D hdr;
void main(){
    vec2 pixel=1./vec2(textureSize(hdr,0));
    vec3 sum=vec3(0.);float weight=0.;
    for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++){
        vec3 c=texture(hdr,st+vec2(i,j)*pixel*2.3).rgb;
        c=clamp(c,vec3(0),vec3(8));
        float w=float(3-i*i-j*j);weight+=w;
        sum+=c*w*smoothstep(.27,1.06,max(c.r,max(c.g,c.b)));
    }
    color=vec4(sum/weight,1.);
}
