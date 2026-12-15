cmake_minimum_required(VERSION 3.24)

project(XYRONITE
    VERSION 0.1.0
    DESCRIPTION "XYRONITE Windows cosmetic companion launcher"
    LANGUAGES CXX
)

add_executable(XYRONITE WIN32
    src/main.cpp
)

target_compile_features(XYRONITE PRIVATE cxx_std_20)

if(MSVC)
    target_compile_options(XYRONITE PRIVATE /W4 /permissive- /EHsc /utf-8)
    target_compile_definitions(XYRONITE PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_link_libraries(XYRONITE PRIVATE comctl32 shell32)
endif()
