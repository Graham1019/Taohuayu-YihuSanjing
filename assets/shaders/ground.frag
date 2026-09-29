#version 330 core
out vec4 FragColor;
uniform vec3 groundColor;

void main()
{
    FragColor = vec4(groundColor, 1.0);
}
