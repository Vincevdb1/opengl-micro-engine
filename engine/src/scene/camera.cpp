#include <engine/scene/camera.h>

#include <glm/gtc/matrix_transform.hpp>

namespace engine {

glm::mat4 Camera::viewProjection(float aspect) const {
    const glm::mat4 view = glm::lookAt(position, position + orientation, up);
    const glm::mat4 projection = glm::perspective(glm::radians(fovDegrees), aspect, nearPlane, farPlane);
    return projection * view;
}

} // namespace engine
