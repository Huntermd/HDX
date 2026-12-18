cmake_minimum_required(VERSION 3.16)

project(HDX LANGUAGES CXX)

option(HDX_BUILD_DEV "Build HDX development executable" ON)

# HDX static library
add_library(HDX STATIC
    src/HDXCore.cpp
    src/Tiles.cpp
    src/stb.cpp
)

add_library(HDX::HDX ALIAS HDX)

target_include_directories(HDX PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_features(HDX PUBLIC cxx_std_17)

# Development executable
if(HDX_BUILD_DEV)

    add_executable(HDXDev
        src/HDX.cpp
    )

    target_link_libraries(HDXDev PRIVATE HDX::HDX)

    target_compile_definitions(HDXDev PRIVATE
        DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
    )

    # Add existing SDL configuration here.

endif()