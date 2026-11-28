cmake_minimum_required(VERSION 3.10)
project(tinyrenderer)
set(CMAKE_CXX_STANDARD 17)
if(MSVC)
    add_compile_options(/utf-8)
endif()
add_executable(tinyrenderer 
main.cpp 
tgaimage.cpp 
model.cpp 
windowseries.cpp 
profiler.cpp 
renderer.cpp)
set_target_properties(tinyrenderer PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")