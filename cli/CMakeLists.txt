# SPDX-FileCopyrightText: 2025 kdenlive-cpp-cli contributors
# SPDX-License-Identifier: GPL-3.0-only

set(CLI_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/app.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/create/create.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/list_profiles/list_profiles.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/list_effects/list_effects.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/track/add.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/track/remove.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/track/effect_add.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/track/effect_remove.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/track/effect_list.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/track/effect_set.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/track/mute.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/assets/import.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/assets/remove.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/assets/list.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/assets/utils.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/clips/add.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/clips/remove.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/clips/list.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/clips/move.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/clips/trim.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/clips/cut.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/clips/extract_image.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/clips/align.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/clips/shift.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/clips/rename.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/clips/effect_add.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/clips/effect_remove.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/clips/effect_list.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/clips/effect_set.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/clips/volume.cpp
    # FIXME: disabled — see main.cpp comment
    # ${CMAKE_CURRENT_SOURCE_DIR}/commands/clips/fade_add.cpp
    # ${CMAKE_CURRENT_SOURCE_DIR}/commands/clips/fade_remove.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/commands/clips/utils.cpp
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
