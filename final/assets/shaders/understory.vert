#version 330 core
// Project measured tree scale onto the local ground tile. The separate
// direct-light shadow maps still use the actual leaf, trunk and branch meshes.
layout(location=0) in vec4 plant;
layout(location=1) in vec4 angleAndDeck;
layout(location=2) in vec4 dye;
uniform int layer;
uniform vec3 tile;
out float deck;
flat out vec4 mark;
out vec2 off;
flat out vec2 sizeM;
void main(){
    vec2 corners=vec2(float(gl_VertexID&1),float((gl_VertexID>>1)&1));
    mark=dye;sizeM=plant.zw;
    off=(corners*2.-1.)*sizeM;
    deck=angleAndDeck.z+angleAndDeck.w*off.x;
    if(layer!=0){
        vec2 u=angleAndDeck.xy,v=vec2(-u.y,u.x);
        vec2 stamp=(plant.xy-tile.xy)+u*off.x+v*off.y;
        gl_Position=vec4(stamp*(2.*tile.z),0.,1.);
        return;
    }
    float extent=plant.z<0.?9.76:max(plant.z*4.5,abs(plant.w)*1.28);
    sizeM=plant.zw;
    off=(corners*2.-1.)*extent;
    gl_Position=vec4(((plant.xy-tile.xy)+off)*(2.*tile.z),0.,1.);
}
