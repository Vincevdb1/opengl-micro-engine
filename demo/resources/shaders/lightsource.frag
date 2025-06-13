in vec3 FragPos;
in vec3 Normal;
in vec3 LocalPos;
in vec3 LocalNormal;

layout (location = 0) out vec4 FragColor;
layout (location = 1) out vec4 BrightColor; // For bloom

uniform vec3 objectColor; // Emitted light: the lamp color times its brightness

uniform vec3 viewPos;
uniform vec3 sunDirection;
uniform vec3 keyLightDirection;
uniform vec3 keyLightColor;
uniform vec3 ambientSky;
uniform vec3 ambientGround;
uniform vec3 fogColor;
uniform float fogDensity;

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

// The glass pane of a lantern: frosted glass with the flame behind it.
void main()
{
    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);

    // Coordinates on the pane: across (horizontal) and up. The cube is axis aligned in model space.
    vec3 n = abs(LocalNormal);
    float across = n.x > 0.5 ? LocalPos.z : LocalPos.x;
    float up = LocalPos.y;
    bool sidePane = n.y < 0.5;

    // A tall flame a little below the middle, seen through frosted glass.
    vec2 flame = vec2(across * 2.2, (up + 0.08) * 1.3);
    float core = exp(-dot(flame, flame) * 9.0);
    // The glass is darker near the frame.
    float edge = max(abs(across), abs(up));
    float frame = 1.0 - smoothstep(0.36, 0.5, edge) * 0.6;
    float glow = sidePane ? (0.35 + 2.2 * core) * frame : 0.2;

    // Deep orange at the edge of the pane, pale yellow in the flame.
    vec3 tint = mix(vec3(0.9, 0.55, 0.3), vec3(1.25, 1.1, 0.85), core);
    vec3 emissive = objectColor * tint * glow;

    // By day the glass is pale and reflects the sky.
    vec3 ambient = mix(ambientGround, ambientSky, norm.y * 0.5 + 0.5);
    vec3 glass = vec3(0.75, 0.8, 0.78);
    vec3 lit = glass * 0.3 * (ambient + keyLightColor * max(dot(norm, keyLightDirection), 0.0));
    float fresnel = pow(1.0 - max(dot(norm, viewDir), 0.0), 4.0);
    lit += ambientSky * fresnel * 0.4;

    FragColor = vec4(applyFog(lit + emissive, FragPos), 1.0);
    BrightColor = vec4(emissive, 1.0);
}
