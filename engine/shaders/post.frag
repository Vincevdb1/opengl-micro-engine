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
    1.0 / 16.0, 2.0 / 16.0, 1.0 / 16.0,
    2.0 / 16.0, 4.0 / 16.0, 2.0 / 16.0,
    1.0 / 16.0, 2.0 / 16.0, 1.0 / 16.0  
);

// Laplacian kernel
float kernelEdge[9] = float[](
    -1.0, -1.0, -1.0,
    -1.0,  8.0, -1.0,
    -1.0, -1.0, -1.0
);

void main() {
    vec3 result = vec3(0.0);
    for (int i = 0; i < 9; i++) {
        vec3 texel = texture(screenTexture, TexCoords + offsets[i]).rgb;
        if (effect == 1)
            result += texel * kernelBlur[i];
        else if (effect == 2)
            result += texel * kernelEdge[i];
        else
            result = texture(screenTexture, TexCoords).rgb;
    }
    FragColor = vec4(result, 1.0);
}
