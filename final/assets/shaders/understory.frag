#version 330 core
in vec2 off;
uniform int layer;
in float deck;
flat in vec4 mark;
flat in vec2 sizeM;
layout(location=0) out vec4 occlusion;
void main(){
    // Store premultiplied height so a print on a bridge never marks the
    // shore below or a handrail directly above the deck.
    if(layer==1){
        vec2 t=abs(off)/sizeM;
        float r=dot(pow(t,vec2(mark.y)),vec2(1.));
        float weight=mark.x*(1.-smoothstep(.02,.955,r));
        occlusion=vec4(deck,weight,0.,1.)*weight;
        return;
    }
    if(layer==2){
        vec2 toe=vec2(max(abs(off.x)-.096,0.),off.y);
        if(dot(toe,toe)>.0063)discard;
        occlusion=vec4(deck,mark.xyz);
        return;
    }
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
