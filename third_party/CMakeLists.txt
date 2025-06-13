add_library(glad STATIC glad/src/glad.c)
target_include_directories(glad PUBLIC glad/include)
target_link_libraries(glad PUBLIC ${CMAKE_DL_LIBS})

add_library(stb STATIC stb/src/stb_impl.cpp)
target_include_directories(stb PUBLIC stb/include)

add_library(nlohmann_json INTERFACE)
target_include_directories(nlohmann_json INTERFACE nlohmann/include)
