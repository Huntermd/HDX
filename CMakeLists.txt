cmake_minimum_required(VERSION 3.16)

project(HDX LANGUAGES CXX)

option(HDX_BUILD_DEV "Build HDX development executable" ON)

# HDX static library
add_library(HDX STATIC
    src/HDXCore.cpp
    src/Random.cpp
    src/EncodedTiles.cpp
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
option(HDX_BUILD_TESTS "Build HDX tests" OFF)
if(HDX_BUILD_TESTS)
    enable_testing()
    add_executable(HDXRandomTest tests/RandomTest.cpp)
    target_link_libraries(HDXRandomTest PRIVATE HDX::HDX)
    add_test(NAME RandomImages COMMAND HDXRandomTest)
    add_executable(HDXSpriteTest tests/SpriteTest.cpp)
    target_link_libraries(HDXSpriteTest PRIVATE HDX::HDX)
    add_test(NAME SpriteData COMMAND HDXSpriteTest)
    add_executable(HDXEncodedTest tests/EncodedTest.cpp)
    target_link_libraries(HDXEncodedTest PRIVATE HDX::HDX)
    add_test(NAME EncodedTiles COMMAND HDXEncodedTest)
endif()
