#version 330 core
in vec3 worldNormal;
in float budHeight;
uniform vec3 lightDirection;
uniform float tone;
out vec4 FragColor;
void main()
{
    float t=clamp(budHeight,0.0,1.0);
    vec3 green=mix(vec3(0.08,0.24,0.045),vec3(0.30,0.52,0.12),t);
    float diffuse=max(dot(normalize(worldNormal),normalize(-lightDirection)),0.0);
    FragColor=vec4(green*tone*(0.30+0.70*diffuse),1.0);
}
