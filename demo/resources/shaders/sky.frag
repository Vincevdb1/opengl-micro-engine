in vec3 WorldDir;

layout(location = 0) out vec4 FragColor;
layout(location = 1) out vec4 BrightColor;

uniform vec3 sunDirection;
uniform vec3 skyZenith;
uniform vec3 skyHorizon;

const vec3 kSunsetGlow = vec3(1.0, 0.42, 0.12);

float hash(vec3 p)
{
    p = fract(p * 0.3183099 + 0.1);
    p *= 17.0;
    return fract(p.x * p.y * p.z * (p.x + p.y + p.z));
}

// The color at the horizon, with an orange glow around the sun when it is low.
vec3 horizonColor(vec3 dir)
{
    float sunAmount = max(dot(dir, sunDirection), 0.0);
    float lowSun = exp(-pow(sunDirection.y / 0.2, 2.0));
    return skyHorizon + kSunsetGlow * pow(sunAmount, 6.0) * lowSun * 0.8;
}

void main()
{
    vec3 dir = normalize(WorldDir);
    float sunCos = dot(dir, sunDirection);
    float aboveHorizon = smoothstep(-0.01, 0.01, dir.y);

    // Gradient from the horizon to the zenith. Below the horizon, the fog color, so the far ground blends in.
    vec3 horizon = horizonColor(dir);
    vec3 color = mix(horizon, skyZenith, pow(max(dir.y, 0.0), 0.45));

    // Sun: a disk and a soft halo. It turns orange near the horizon.
    vec3 sunColor = mix(vec3(1.0, 0.45, 0.18), vec3(1.0, 0.93, 0.82), smoothstep(0.0, 0.35, sunDirection.y));
    float sunDisk = smoothstep(0.99955, 0.9998, sunCos) * aboveHorizon;
    vec3 sun = sunColor * (sunDisk * 20.0 + pow(max(sunCos, 0.0), 300.0) * 1.5);

    // Moon, opposite the sun, with a little shading so it is not a flat disk.
    vec3 moonDir = -sunDirection;
    float night = 1.0 - smoothstep(-0.25, 0.0, sunDirection.y);
    float moonCos = dot(dir, moonDir);
    float moonDisk = smoothstep(0.99965, 0.99985, moonCos) * aboveHorizon;
    float moonSpots = 0.8 + 0.2 * hash(floor(dir * 2500.0));
    vec3 moon = vec3(0.85, 0.9, 1.0) * (moonDisk * 3.0 * moonSpots + pow(max(moonCos, 0.0), 400.0) * 0.25) * night;

    // Stars: a sparse random point in some cells of a 3D grid around the camera.
    vec3 cellPos = dir * 300.0;
    vec3 cell = floor(cellPos);
    float starRandom = hash(cell);
    float star = 0.0;
    if (starRandom > 0.994) {
        float size = length(cellPos - cell - 0.5);
        star = smoothstep(0.3, 0.0, size) * (starRandom - 0.994) / 0.006;
    }
    vec3 stars = vec3(0.9, 0.95, 1.0) * star * 4.0 * night * smoothstep(0.0, 0.2, dir.y);

    color += sun + moon + stars;
    FragColor = vec4(color, 1.0);
    BrightColor = vec4(sunColor * sunDisk * 0.08 + moon * 0.3 + stars * 0.4, 1.0);
}
