#version 330 core
in vec2 off;
flat in vec2 sizeM;
layout(location=0) out vec4 occlusion;
void main(){
    float d=length(off),radius=abs(sizeM.y);
    if(sizeM.x<0.){
        float h=max(2.,-sizeM.x);
        float slope=h*inversesqrt(h*h+d*d);
        float lamp=(1.-smoothstep(5.18,9.76,d))*slope*slope*slope;
        occlusion=vec4(0.,0.,0.,lamp);
        return;
    }
    float trunk=1.-smoothstep(.54*sizeM.x,4.22*sizeM.x,d);
    float leaf=1.-smoothstep(.05*radius,1.274*radius,d);
    // Sum fractional sky coverage, keeping deciduous layers separate.
    float shade=leaf*(.239+.127*smoothstep(1.,4.,radius));
    occlusion=vec4(.88*trunk*trunk,sizeM.y<0.?shade:0.,sizeM.y>0.?shade:0.,0.);
}
