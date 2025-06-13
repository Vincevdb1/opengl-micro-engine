out vec4 FragColor;
in vec2 TexCoords;

uniform sampler2D scene;
uniform sampler2D bloomBlur;
uniform float bloomIntensity;
uniform float exposure = 1.0;

// Filmic tone curve (Narkowicz ACES fit): more contrast and saturation than Reinhard.
vec3 acesFilm(vec3 x) {
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

void main() {
    vec3 hdrColor = texture(scene, TexCoords).rgb;
    vec3 bloomColor = texture(bloomBlur, TexCoords).rgb;

    // Additive blending
    hdrColor += bloomColor * bloomIntensity;

    FragColor = vec4(acesFilm(hdrColor * exposure), 1.0);
}
