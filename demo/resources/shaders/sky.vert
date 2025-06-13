// Fullscreen quad at the far plane. WorldDir is the view ray through each corner.
layout(location = 0) in vec3 aPos;

uniform mat4 camMatrix;
uniform vec3 viewPos;

out vec3 WorldDir;

void main()
{
    vec4 farPoint = inverse(camMatrix) * vec4(aPos.xy, 1.0, 1.0);
    WorldDir = farPoint.xyz / farPoint.w - viewPos;
    // Just in front of the cleared depth (1.0), so the depth test passes and every object hides the sky.
    gl_Position = vec4(aPos.xy, 0.999999, 1.0);
}
