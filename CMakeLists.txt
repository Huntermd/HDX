# CMakeList.txt : Top-level CMake project file, do global configuration
# and include sub-projects here.
#
cmake_minimum_required (VERSION 3.8)

# Enable Hot Reload for MSVC compilers if supported.


project ("HDX")
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable (HDX "src/HDX.cpp" "src/HDX.h" "src/HDXCore.h" "src/HDXCore.cpp" "src/Tiles.h""src/Tiles.cpp")

target_compile_definitions(HDX PRIVATE
    DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
)
# Include sub-projec