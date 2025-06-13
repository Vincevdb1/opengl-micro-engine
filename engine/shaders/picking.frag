out vec4 FragColor;

uniform vec3 pickColor;

void main() {
    FragColor = vec4(pickColor, 1.0);  // object ID as a color
}
