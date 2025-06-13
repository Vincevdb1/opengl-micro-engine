layout(location = 0) in vec3 aPos;

out vec3 FragPos;

uniform mat4 camMatrix;
uniform mat4 model;

void main()
{
    FragPos = vec3(model * vec4(aPos, 1.0));
    gl_Position = camMatrix * vec4(FragPos, 1.0);
}
