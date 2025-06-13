add_executable(rollercoaster
    main.cpp
    rollercoaster_demo.h rollercoaster_demo.cpp
    track.h track.cpp
    day_night.h day_night.cpp
)

target_link_libraries(rollercoaster PRIVATE engine glfw glm::glm)
target_compile_definitions(rollercoaster PRIVATE GLM_ENABLE_EXPERIMENTAL)

# Runtime layout next to the executable:
#   resources/engine/shaders/...  (engine shaders, copied by the engine)
#   resources/demo/...            (demo shaders, textures, models)
engine_bundle_shaders(rollercoaster)

# Runs on every build, so edited resources reach the build directory.
add_custom_target(rollercoaster_resources ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/resources"
            "$<TARGET_FILE_DIR:rollercoaster>/resources/demo"
    COMMENT "Copying demo resources next to the executable"
    VERBATIM
)
add_dependencies(rollercoaster rollercoaster_resources)

install(TARGETS rollercoaster RUNTIME DESTINATION bin)
install(DIRECTORY resources/ DESTINATION bin/resources/demo)
