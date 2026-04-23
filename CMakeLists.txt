cmake_minimum_required(VERSION 3.21)
project(KerrGL VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/utf-8)
endif()

find_package(GLEW   REQUIRED)
find_package(glfw3  CONFIG REQUIRED)
find_package(glm    CONFIG REQUIRED)
find_package(OpenGL REQUIRED)

set(DEPS glfw GLEW::GLEW glm::glm OpenGL::GL)

# 3D Kerr raytracer — geodesic physics in shaders/kerr.comp (GLSL 4.30 compute).
# src/physics.h / src/physics.cpp are a standalone CPU Schwarzschild reference.
add_executable(KerrGL src/main.cpp)
target_link_libraries(KerrGL PRIVATE ${DEPS})
target_include_directories(KerrGL PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

# 2D gravitational lensing demo (standalone)
add_executable(Lensing2D src/lensing.cpp)
target_link_libraries(Lensing2D PRIVATE ${DEPS})
target_include_directories(Lensing2D PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

# Copy all shaders next to the executables after build
file(GLOB SHADERS
    "${CMAKE_CURRENT_SOURCE_DIR}/shaders/*.vert"
    "${CMAKE_CURRENT_SOURCE_DIR}/shaders/*.frag"
    "${CMAKE_CURRENT_SOURCE_DIR}/shaders/*.comp"
)
foreach(shader ${SHADERS})
    add_custom_command(TARGET KerrGL POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${shader} $<TARGET_FILE_DIR:KerrGL>
    )
endforeach()
