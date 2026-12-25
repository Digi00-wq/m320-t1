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

find_package(absl REQUIRED)

add_executable(airfoil_optimizer
    main.cpp
    airfoil.cpp
    measurer.cpp
    optimizer.cpp
    display.cpp
    files.cpp
    placeholder_fitness_function.cpp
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
    absl::btree
    absl::status
    absl::statusor
    absl::strings
)
# END AI
