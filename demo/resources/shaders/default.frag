in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

layout(location = 0) out vec4 FragColor;
layout(location = 1) out vec4 BrightColor;

uniform sampler2D diffuse0;
uniform vec3 objectColor;
uniform vec3 emission; // emitted light, also sent to the bloom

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

void main()
{
    vec3 albedo = texture(diffuse0, TexCoords).rgb * objectColor;
    vec3 color = shade(albedo, normalize(Normal), FragPos, 0.4, 32.0) + emission;
    FragColor = vec4(applyFog(color, FragPos), 1.0);
    BrightColor = vec4(emission, 1.0);
}
