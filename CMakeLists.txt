cmake_minimum_required(VERSION 3.15)
project(GLUE LANGUAGES CXX)

add_executable(glue src/main.cpp src/GLUE.cpp)
target_compile_features(glue PRIVATE cxx_std_17)
set_target_properties(glue PROPERTIES CXX_EXTENSIONS OFF)

if(MSVC)
    target_compile_options(glue PRIVATE /utf-8)
endif()
