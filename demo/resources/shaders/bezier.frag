in vec3 FragPos;

layout(location = 0) out vec4 FragColor;
layout(location = 1) out vec4 BrightColor;

struct Light {
    vec3 position;
    vec3 color;
};

uniform Light lights[16];
uniform int numLights;

uniform vec3 viewPos;
uniform vec3 sunDirection;
uniform vec3 keyLightDirection;
uniform vec3 keyLightColor;
uniform vec3 ambientSky;
uniform vec3 ambientGround;
uniform vec3 fogColor;
uniform float fogDensity;

// Hemisphere ambient, the key light (sun or moon) and the lamps, with Blinn-Phong highlights.
vec3 shade(vec3 albedo, vec3 norm, vec3 fragPos, float specularStrength, float shininess)
{
    vec3 viewDir = normalize(viewPos - fragPos);
    vec3 ambient = mix(ambientGround, ambientSky, norm.y * 0.5 + 0.5);

    float keyDiffuse = max(dot(norm, keyLightDirection), 0.0);
    vec3 keyHalf = normalize(keyLightDirection + viewDir);
    float keySpecular = pow(max(dot(norm, keyHalf), 0.0), shininess) * keyDiffuse;
    vec3 diffuse = ambient + keyLightColor * keyDiffuse;
    vec3 specular = keyLightColor * keySpecular * specularStrength;

    for (int i = 0; i < numLights; ++i) {
        vec3 toLight = lights[i].position - fragPos;
        float distance = length(toLight);
        vec3 lightDir = toLight / distance;
        float attenuation = 1.0 / (1.0 + 0.35 * distance + 0.15 * distance * distance);
        float lampDiffuse = max(dot(norm, lightDir), 0.0);
        vec3 lampHalf = normalize(lightDir + viewDir);
        diffuse += lights[i].color * lampDiffuse * attenuation;
        specular += lights[i].color * pow(max(dot(norm, lampHalf), 0.0), shininess) * lampDiffuse * attenuation *
                    specularStrength;
    }
    return albedo * diffuse + specular;
}

// Distance fog in the sky color, with the sunset glow when looking toward a low sun.
vec3 applyFog(vec3 color, vec3 fragPos)
{
    vec3 toFrag = fragPos - viewPos;
    float distance = length(toFrag);
    float visibility = exp(-pow(distance * fogDensity, 2.0));
    float sunAmount = max(dot(toFrag / distance, sunDirection), 0.0);
    float lowSun = exp(-pow(sunDirection.y / 0.2, 2.0));
    vec3 fog = fogColor + vec3(1.0, 0.42, 0.12) * pow(sunAmount, 6.0) * lowSun * 0.8;
    return mix(fog, color, visibility);
}

float hash(vec2 p)
{
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

float valueNoise(vec2 p)
{
    vec2 cell = floor(p);
    vec2 f = fract(p);
    vec2 u = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(cell), hash(cell + vec2(1.0, 0.0)), u.x),
               mix(hash(cell + vec2(0.0, 1.0)), hash(cell + vec2(1.0, 1.0)), u.x), u.y);
}

void main()
{
    // Gravel: a warm gray with small stones and larger worn areas. Detail fades with distance.
    vec2 p = FragPos.xz;
    float pixel = length(fwidth(p));
    float stones = mix(0.5, valueNoise(p * 14.0), 1.0 - smoothstep(0.3, 0.9, pixel * 14.0));
    float wear = valueNoise(p * 0.8);
    vec3 albedo = vec3(0.40, 0.36, 0.31) * (0.7 + 0.5 * stones) * (0.85 + 0.3 * wear);

    vec3 color = shade(albedo, vec3(0.0, 1.0, 0.0), FragPos, 0.15, 24.0);
    FragColor = vec4(applyFog(color, FragPos), 1.0);
    BrightColor = vec4(0.0, 0.0, 0.0, 1.0);
}
