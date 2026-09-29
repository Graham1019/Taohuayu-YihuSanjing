#version 330 core
in vec2 skyUV;
out vec4 FragColor;

void main()
{
    // v=0 为北极，v=1 为南极；仅以纬度渐变验证球面，无纹理采样。
    vec3 zenith = vec3(0.12, 0.32, 0.65);
    vec3 nadir = vec3(0.70, 0.82, 0.92);
    FragColor = vec4(mix(zenith, nadir, skyUV.y), 1.0);
}
