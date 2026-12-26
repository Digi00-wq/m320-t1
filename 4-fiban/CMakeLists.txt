# START AI (Google Antigravity)
cmake_minimum_required(VERSION 3.20)
project(airfoil_optimizer LANGUAGES CXX)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(NOT CMAKE_BINARY_DIR STREQUAL CMAKE_SOURCE_DIR)
    execute_process(COMMAND ${CMAKE_COMMAND} -E create_symlink
        ${CMAKE_BINARY_DIR}/compile_commands.json
        ${CMAKE_SOURCE_DIR}/compile_commands.json
    )
endif()

find_package(absl REQUIRED)
find_package(onnxruntime REQUIRED)
find_package(OpenMP REQUIRED)

add_library(airfoil_optimizer_lib SHARED
    airfoil.cpp
    measurer.cpp
    optimizer.cpp
    display.cpp
    files.cpp
    cli.cpp
    placeholder_fitness_function.cpp
)

set_target_properties(airfoil_optimizer_lib PROPERTIES
    OUTPUT_NAME "airfoil_optimizer"
)

target_compile_options(airfoil_optimizer_lib PRIVATE
    -fno-exceptions
    -fno-rtti
    -Wall
    -Wextra
)

target_link_libraries(airfoil_optimizer_lib PUBLIC
    absl::btree
    absl::span
    absl::status
    absl::statusor
    absl::strings
    onnxruntime::onnxruntime
    OpenMP::OpenMP_CXX
)

add_executable(airfoil_optimizer
    main.cpp
)

set_target_properties(airfoil_optimizer PROPERTIES
    OUTPUT_NAME "airfoil_optimizer.out"
)

target_compile_options(airfoil_optimizer PRIVATE
    -fno-exceptions
    -fno-rtti
    -Wall
    -Wextra
)

target_link_libraries(airfoil_optimizer PRIVATE
    airfoil_optimizer_lib
)
# END AI
