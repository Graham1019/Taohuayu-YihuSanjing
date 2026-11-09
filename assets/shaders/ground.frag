#version 330 core
in vec2 groundUV;
in vec3 worldNormal;
in float worldHeight;
out vec4 FragColor;
uniform sampler2D groundTexture;
uniform sampler2D hillTexture;
uniform sampler2D sparseTexture;
// Direction in which light travels, shared with tree.frag.
uniform vec3 lightDirection;

// Also compiled verbatim as C++/GLM by MaterialCheck (no duplicate formula).
vec3 terrainWeights(float height, float normalY)
{
    float slope = 1.0f - clamp(normalY, 0.0f, 1.0f);
    float hill = 1.0f - (1.0f - smoothstep(3.0f, 15.0f, height))
                       * (1.0f - smoothstep(0.025f, 0.18f, slope));
    float sparse = 1.0f - (1.0f - smoothstep(18.0f, 29.0f, height))
                         * (1.0f - smoothstep(0.16f, 0.36f, slope));
    vec3 weights = vec3((1.0f - hill) * (1.0f - sparse), hill * (1.0f - sparse), sparse);
    return weights / (weights.x + weights.y + weights.z);
}

void main()
{
    vec3 normal = normalize(worldNormal);
    vec3 weights = terrainWeights(worldHeight, normal.y);
    vec3 base = texture(groundTexture, groundUV).rgb;
    vec3 hill = texture(hillTexture, groundUV).rgb * vec3(0.78, 0.86, 0.72);
    vec3 sparse = texture(sparseTexture, groundUV).rgb * vec3(1.08, 1.02, 0.88);
    vec3 albedo = base * weights.x + hill * weights.y + sparse * weights.z;
    float diffuse = max(dot(normal, normalize(-lightDirection)), 0.0);
    FragColor = vec4(albedo * (0.38 + 0.62 * diffuse), 1.0);
}
