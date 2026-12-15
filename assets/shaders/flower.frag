#version 330 core
in vec3 worldNormal;
in vec2 uv;
uniform vec3 lightDirection;
uniform float tone;
uniform int material;
out vec4 FragColor;
void main(){
    vec3 color;
    if(material==0) {
        color=mix(vec3(.78,.16,.34),vec3(1,.68,.77),smoothstep(0,.48,uv.y));
        color=mix(color,vec3(1,.86,.89),smoothstep(.48,1,uv.y));
        color*=.98+.02*cos(uv.x*48+uv.y*7);
    } else if(material==1) color=vec3(.18,.34,.08);
    else if(material==2) color=vec3(1,.79,.70);
    else if(material==3) color=vec3(.96,.64,.15);
    else if(material==5) color=vec3(.34,.25,.18);
    else {
        float vein=1-smoothstep(.008,.04,abs(uv.x-.5));
        color=mix(vec3(.12,.35,.075),vec3(.36,.52,.15),vein);
        color*=.95+.08*abs(uv.x-.5)*2;
    }
    vec3 n=normalize(worldNormal)*(gl_FrontFacing?1:-1);
    float lambert=max(dot(n,normalize(-lightDirection)),0);
    FragColor=vec4(color*tone*(material==5?(.30+.70*lambert):(.40+.60*lambert)),1);
}
