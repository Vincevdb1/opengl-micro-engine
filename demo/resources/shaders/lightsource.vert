layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec3 aColor;
layout (location = 3) in vec2 aTexCoords;

out vec3 FragPos;
out vec3 Normal;
out vec3 LocalPos;    // position on the unit cube, each axis in [-0.5, 0.5]
out vec3 LocalNormal;

uniform mat4 model;
uniform mat4 camMatrix;

void main()
{
    FragPos = vec3(model * vec4(aPos, 1.0));
    Normal = mat3(transpose(inverse(model))) * aNormal;
    LocalPos = aPos;
    LocalNormal = aNormal;

    gl_Position = camMatrix * vec4(FragPos, 1.0);
}
