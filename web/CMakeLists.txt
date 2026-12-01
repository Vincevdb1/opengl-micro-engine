# Emscripten build of the demo. Use ./web.sh.
cmake_minimum_required(VERSION 3.20)
project(rollercoaster_web C CXX)

if(NOT EMSCRIPTEN)
    message(FATAL_ERROR "Configure this project with emcmake (see web.sh).")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(PROJECT_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/..")

add_compile_options(-fexceptions)
add_link_options(-fexceptions)

add_library(glad INTERFACE)
target_include_directories(glad INTERFACE glad/include)

add_library(glfw INTERFACE)
target_compile_options(glfw INTERFACE --use-port=contrib.glfw3)
target_link_options(glfw INTERFACE --use-port=contrib.glfw3)

add_library(opengl_web INTERFACE)
add_library(OpenGL::GL ALIAS opengl_web)

# The emcmake toolchain only searches the Emscripten sysroot; the dev shell sets GLM_INCLUDE_DIR.
find_path(GLM_INCLUDE_DIR glm/glm.hpp PATHS ENV GLM_INCLUDE_DIR NO_CMAKE_FIND_ROOT_PATH)
if(NOT GLM_INCLUDE_DIR)
    message(FATAL_ERROR "glm not found. Set GLM_INCLUDE_DIR to the directory that contains glm/glm.hpp.")
endif()
add_library(glm_web INTERFACE)
target_include_directories(glm_web SYSTEM INTERFACE "${GLM_INCLUDE_DIR}")
add_library(glm::glm ALIAS glm_web)

add_library(stb STATIC "${PROJECT_ROOT}/third_party/stb/src/stb_impl.cpp")
target_include_directories(stb PUBLIC "${PROJECT_ROOT}/third_party/stb/include")

add_library(nlohmann_json INTERFACE)
target_include_directories(nlohmann_json INTERFACE "${PROJECT_ROOT}/third_party/nlohmann/include")

add_subdirectory("${PROJECT_ROOT}/engine" engine)
add_subdirectory("${PROJECT_ROOT}/demo" demo)

set(WEB_RESOURCES "${CMAKE_CURRENT_BINARY_DIR}/demo/resources")

set_target_properties(rollercoaster PROPERTIES OUTPUT_NAME index SUFFIX ".html")
target_link_options(rollercoaster PRIVATE
    -sMIN_WEBGL_VERSION=2
    -sMAX_WEBGL_VERSION=2
    -sALLOW_MEMORY_GROWTH=1
    -sENVIRONMENT=web
    "--shell-file=${CMAKE_CURRENT_SOURCE_DIR}/shell.html"
    "--pre-js=${CMAKE_CURRENT_SOURCE_DIR}/pre.js"
    "--preload-file=${WEB_RESOURCES}@/resources"
    "--exclude-file=${WEB_RESOURCES}/demo/models"
    "--exclude-file=${WEB_RESOURCES}/demo/textures/fire.png"
)

# Relink when a resource changes, so the .data file stays current.
file(GLOB_RECURSE WEB_RESOURCE_SOURCES CONFIGURE_DEPENDS
    "${PROJECT_ROOT}/demo/resources/*"
    "${PROJECT_ROOT}/engine/shaders/*"
)
set_property(TARGET rollercoaster APPEND PROPERTY LINK_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/shell.html"
    "${CMAKE_CURRENT_SOURCE_DIR}/pre.js"
    ${WEB_RESOURCE_SOURCES}
)
