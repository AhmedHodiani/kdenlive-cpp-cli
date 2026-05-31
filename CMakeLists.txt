cmake_minimum_required(VERSION 3.16)
project(kdenlive-cpp-cli VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find Qt6
find_package(Qt6 REQUIRED COMPONENTS Core Xml)

# Find MLT
find_package(PkgConfig REQUIRED)
pkg_check_modules(MLT REQUIRED mlt++-7 mlt-framework-7)

add_executable(kdenlive-cpp-cli
    src/main.cpp
    src/projectcreator.cpp
    src/projectcreator.h
    src/trackmanager.cpp
    src/trackmanager.h
    src/profileloader.cpp
    src/profileloader.h
)

target_include_directories(kdenlive-cpp-cli PRIVATE
    ${MLT_INCLUDE_DIRS}
    src
)

target_link_libraries(kdenlive-cpp-cli PRIVATE
    Qt6::Core
    Qt6::Xml
    ${MLT_LIBRARIES}
)

target_compile_options(kdenlive-cpp-cli PRIVATE ${MLT_CFLAGS_OTHER})
