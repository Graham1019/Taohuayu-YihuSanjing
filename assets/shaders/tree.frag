#version 330 core
in vec3 worldNormal;
out vec4 FragColor;
uniform vec3 barkColor;
uniform vec3 lightDirection;
void main()
{
    float diffuse = max(dot(normalize(worldNormal), normalize(-lightDirection)), 0.0);
    FragColor = vec4(barkColor * (0.30 + 0.70 * diffuse), 1.0);
}
