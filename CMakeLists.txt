cmake_minimum_required(VERSION 3.20)
project(rollercoaster)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(glfw3 3.4 REQUIRED)
find_package(glm REQUIRED)
find_package(OpenGL REQUIRED)

add_subdirectory(third_party)
add_subdirectory(engine)

add_subdirectory(demo)
