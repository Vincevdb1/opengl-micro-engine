in vec3 FragPos;
in vec3 Normal;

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

// Procedural grass: no texture, so no visible tiling. All noise is in world space (x, z).

float hash(vec2 p)
{
    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}

// Smooth value noise in [0, 1].
float valueNoise(vec2 p)
{
    vec2 cell = floor(p);
    vec2 f = fract(p);
    vec2 u = f * f * (3.0 - 2.0 * f);
    float a = hash(cell);
    float b = hash(cell + vec2(1.0, 0.0));
    float c = hash(cell + vec2(0.0, 1.0));
    float d = hash(cell + vec2(1.0, 1.0));
    return mix(mix(a, b, u.x), mix(c, d, u.x), u.y);
}

// Four octaves. Octaves smaller than about a pixel fade to their average (0.5), so far grass does not flicker.
float fbm(vec2 p, float pixelSize)
{
    float sum = 0.0;
    float amplitude = 0.5;
    for (int i = 0; i < 4; ++i) {
        float detail = 1.0 - smoothstep(0.3, 0.9, pixelSize);
        sum += amplitude * mix(0.5, valueNoise(p), detail);
        p = p * 2.03 + vec2(17.1, 9.7);
        pixelSize *= 2.03;
        amplitude *= 0.5;
    }
    return sum / 0.9375;
}

const vec3 kLushGrass = vec3(0.10, 0.20, 0.06);
const vec3 kGrass = vec3(0.20, 0.27, 0.09);
const vec3 kDryGrass = vec3(0.40, 0.35, 0.17);
const vec3 kDarkGrass = vec3(0.05, 0.11, 0.04);

void main()
{
    vec2 p = FragPos.xz;
    // World size of one pixel here, to fade detail that the screen cannot show.
    float pixel = length(fwidth(p));

    // Large patches of lush and dry grass (tens of meters), then clumps (about 1 m), then blades.
    float patches = fbm(p * 0.035, pixel * 0.035);
    float clumps = fbm(p * 0.6, pixel * 0.6);
    float tufts = mix(0.5, valueNoise(p * 9.0), 1.0 - smoothstep(0.3, 0.9, pixel * 9.0));
    // Blades: noise stretched along a direction that turns slowly over the field.
    float bladeAngle = valueNoise(p * 0.08) * 3.1416;
    vec2 bladeAxis = vec2(cos(bladeAngle), sin(bladeAngle));
    vec2 bladeP = vec2(dot(p, bladeAxis) * 60.0, dot(p, vec2(-bladeAxis.y, bladeAxis.x)) * 12.0);
    float blades = mix(0.5, valueNoise(bladeP), 1.0 - smoothstep(0.3, 0.9, pixel * 60.0));

    vec3 albedo = mix(kLushGrass, kGrass, smoothstep(0.35, 0.6, patches));
    albedo = mix(albedo, kDryGrass, smoothstep(0.55, 0.72, patches) * 0.85);
    albedo = mix(albedo, kDarkGrass, smoothstep(0.55, 0.85, clumps) * 0.5);
    // Small dry specks in the green.
    albedo = mix(albedo, kDryGrass, smoothstep(0.8, 1.0, tufts) * 0.25);
    albedo *= (0.85 + 0.3 * tufts) * (0.7 + 0.6 * blades);

    // Tilt the normal with the clump noise, so the key light makes small bumps.
    float bump = 1.0 - smoothstep(0.3, 0.9, pixel * 0.6);
    vec2 slope = vec2(fbm(p * 0.6 + vec2(0.15, 0.0), pixel * 0.6) - clumps,
                      fbm(p * 0.6 + vec2(0.0, 0.15), pixel * 0.6) - clumps) * 2.5 * bump;
    vec3 norm = normalize(normalize(Normal) - vec3(slope.x, 0.0, slope.y));

    vec3 color = shade(albedo, norm, FragPos, 0.03, 12.0);
    FragColor = vec4(applyFog(color, FragPos), 1.0);
    BrightColor = vec4(0.0, 0.0, 0.0, 1.0);
}
