
in vec2 TexCoords;
out vec4 FragColor;

uniform sampler2D screenTexture;

vec3 rgb2ycbcr(vec3 color) {
    float y  =  0.299 * color.r + 0.587 * color.g + 0.114 * color.b;
    float cb = -0.169 * color.r - 0.331 * color.g + 0.500 * color.b + 0.5;
    float cr =  0.500 * color.r - 0.419 * color.g - 0.081 * color.b + 0.5;
    return vec3(y, cb, cr);
}

void main() {
    vec4 texColor = texture(screenTexture, TexCoords);

    vec3 ycbcr = rgb2ycbcr(texColor.rgb);

    // Green key values in YCbCr
    float cbKey = 0.3;  // Key for green
    float crKey = 0.1;

    // Much wider tolerances for broader green keying
    float cbTol = 0.8;  // Super wide tolerance
    float crTol = 0.9;

    float cbDiff = abs(ycbcr.g - cbKey);
    float crDiff = abs(ycbcr.b - crKey);

    if (cbDiff < cbTol && crDiff < crTol) {
        FragColor = vec4(0.0, 0.0, 0.0, 0.0); // Transparent
    } else {
        FragColor = texColor;
    }
}



