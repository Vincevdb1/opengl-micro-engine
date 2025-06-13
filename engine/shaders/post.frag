out vec4 FragColor;
in vec2 TexCoords;

uniform sampler2D screenTexture;
uniform int effect; // 0 = none, 1 = blur, 2 = edge

const float offset = 1.0 / 300.0;

vec2 offsets[9] = vec2[](
    vec2(-offset,  offset), vec2( 0.0f,  offset), vec2( offset,  offset),
    vec2(-offset,  0.0f),   vec2( 0.0f,  0.0f),   vec2( offset,  0.0f),
    vec2(-offset, -offset), vec2( 0.0f, -offset), vec2( offset, -offset)
);

// Gaussian blur kernel
float kernelBlur[9] = float[](
    1.0 / 16, 2.0 / 16, 1.0 / 16,
    2.0 / 16, 4.0 / 16, 2.0 / 16,
    1.0 / 16, 2.0 / 16, 1.0 / 16  
);

// Laplacian kernel
float kernelEdge[9] = float[](
    -1, -1, -1,
    -1,  8, -1,
    -1, -1, -1
);

void main() {
    vec3 result = vec3(0.0);
    for (int i = 0; i < 9; i++) {
        vec3 sample = texture(screenTexture, TexCoords + offsets[i]).rgb;
        if (effect == 1)
            result += sample * kernelBlur[i];
        else if (effect == 2)
            result += sample * kernelEdge[i];
        else
            result = texture(screenTexture, TexCoords).rgb;
    }
    FragColor = vec4(result, 1.0);
}
