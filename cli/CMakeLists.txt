# SPDX-FileCopyrightText: 2025 kdenlive-cpp-cli contributors
# SPDX-License-Identifier: GPL-3.0-only

set(CLI_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/app.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/create.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/add_track.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/remove_track.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/list_profiles.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/assets.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/clips.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/utils/headless.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/utils/track.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/utils/table_printer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/utils/timecode_utils.cpp
)

add_executable(kdenlive-cpp-cli ${CLI_SOURCES})

target_include_directories(kdenlive-cpp-cli PRIVATE
    ${CMAKE_BINARY_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../../kdenlive_src/src
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(kdenlive-cpp-cli PRIVATE kdenliveLib)

# CLI11 requires exceptions; Kdenlive disables them globally
target_compile_options(kdenlive-cpp-cli PRIVATE -fexceptions)
