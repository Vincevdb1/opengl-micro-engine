add_library(engine STATIC
    src/core/application.cpp
    src/core/input.cpp
    src/core/window.cpp
    src/scene/camera.cpp
    src/scene/scene.cpp
    src/scene/fly_camera_controller.cpp
    src/assets/assets.cpp
    src/assets/gltf.cpp
    src/assets/image.cpp
    src/assets/shader_loader.cpp
    src/gl/buffer.cpp
    src/gl/framebuffer.cpp
    src/gl/glsl_header.cpp
    src/gl/shader.cpp
    src/gl/texture.cpp
    src/gl/vertex_array.cpp
    src/render/mesh.cpp
    src/render/model.cpp
    src/render/picking_pass.cpp
    src/render/post_processor.cpp
    src/render/primitives.cpp
    src/math/cubic_bezier.cpp
    src/render/renderer.cpp
)
target_include_directories(engine PUBLIC include)
target_link_libraries(engine PUBLIC glad glfw glm::glm OpenGL::GL)
target_link_libraries(engine PRIVATE stb nlohmann_json)
target_compile_definitions(engine PRIVATE GLM_ENABLE_EXPERIMENTAL)

# Makes `target` carry the engine shaders:
#   - next to the executable as resources/engine/shaders, refreshed on every build
#   - installed to bin/resources/engine/shaders
set_target_properties(engine PROPERTIES ENGINE_SHADER_DIR "${CMAKE_CURRENT_SOURCE_DIR}/shaders")

function(engine_bundle_shaders target)
    get_target_property(shaderDir engine ENGINE_SHADER_DIR)
    add_custom_target(${target}_engine_shaders ALL
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${shaderDir}" "$<TARGET_FILE_DIR:${target}>/resources/engine/shaders"
        COMMENT "Copying engine shaders next to ${target}"
        VERBATIM
    )
    add_dependencies(${target} ${target}_engine_shaders)
    install(DIRECTORY "${shaderDir}/" DESTINATION bin/resources/engine/shaders)
endfunction()
