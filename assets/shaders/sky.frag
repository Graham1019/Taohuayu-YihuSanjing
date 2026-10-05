#version 330 core
in vec2 skyUV;
out vec4 FragColor;
uniform sampler2D skyTexture;

void main()
{
    // 图片首行对应北极 v=0，U 直接使用球体经度坐标。
    FragColor = texture(skyTexture, skyUV);
}
