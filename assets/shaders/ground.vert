#version 330 core
layout (location = 0) in vec3 position;
layout (location = 1) in vec3 normal;
layout (location = 2) in vec2 texCoord;

out vec2 groundUV;
out vec3 worldNormal;
out float worldHeight;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    groundUV = texCoord;
    vec4 worldPosition = model * vec4(position, 1.0);
    worldHeight = worldPosition.y;
    worldNormal = transpose(inverse(mat3(model))) * normal;
    gl_Position = projection * view * worldPosition;
}
