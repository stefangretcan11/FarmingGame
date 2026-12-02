cmake_minimum_required(VERSION 4.3)
project(FermaProiectPG)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(FermaProiectPG main.cpp Camera.cpp Collision.cpp Hud.cpp Scenery.cpp Shader.cpp Mesh.cpp Model3D.cpp tiny_obj_loader.cpp stb_image.cpp)
target_include_directories(FermaProiectPG PRIVATE /usr/local/include)
target_link_directories(FermaProiectPG PRIVATE /usr/local/lib)
target_link_libraries(FermaProiectPG PRIVATE glfw "-framework OpenGL")
target_compile_definitions(FermaProiectPG PRIVATE FARM_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
