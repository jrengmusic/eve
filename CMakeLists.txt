#[[*****************************************************************************
                        Codegen Annotated Source of Truth
————————————————————————————————————————————————————————————————————————————————

            ░░████████████░░████████████░░████████████░░████████████
            ░░████  ░░████░░████  ░░████░░████  ░░████    ░░████
            ░░████        ░░████  ░░████░░████            ░░████
            ░░████        ░░████████████░░████████████    ░░████
            ░░████        ░░████  ░░████        ░░████    ░░████
            ░░████  ░░████░░████  ░░████░░████  ░░████    ░░████
            ░░████████████░░████  ░░████░░████████████    ░░████

————————————————————————————————————————————————————————————————————————————————
                         FOR YOUR EYES ONLY, DO NOT EDIT
******************************************************************************]]

# ==============================================================================
# TOOLCHAIN — language standard, platform targets, compile database
# ==============================================================================

cmake_minimum_required(VERSION 4.2.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON CACHE INTERNAL "")

cmake_host_system_information(RESULT CAST_TOTAL_MEMORY QUERY TOTAL_PHYSICAL_MEMORY)
cmake_host_system_information(RESULT CAST_LOGICAL_CORES QUERY NUMBER_OF_LOGICAL_CORES)
math(EXPR CAST_COMPILE_JOBS "${CAST_TOTAL_MEMORY} / 1280")

if(CAST_COMPILE_JOBS GREATER CAST_LOGICAL_CORES)
    set(CAST_COMPILE_JOBS ${CAST_LOGICAL_CORES})
endif()

set_property(GLOBAL PROPERTY JOB_POOLS compile=${CAST_COMPILE_JOBS})
set(CMAKE_JOB_POOL_COMPILE compile)
set(CMAKE_JOB_POOL_PRECOMPILE_HEADER compile)

option(CAST_SIGN "Run the codesign/wraptool POST_BUILD chain on a Release build" ON)
set(CAST_SIGNING_PROFILE jreng CACHE STRING "Signing profile")
set_property(CACHE CAST_SIGNING_PROFILE PROPERTY STRINGS jreng)
get_property(CAST_SIGNING_PROFILES CACHE CAST_SIGNING_PROFILE PROPERTY STRINGS)
if(NOT CAST_SIGNING_PROFILE IN_LIST CAST_SIGNING_PROFILES)
    message(FATAL_ERROR "CAST: signing profile ${CAST_SIGNING_PROFILE} not in ${CAST_SIGNING_PROFILES}")
endif()
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "macOS deployment target")

if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "macOS architectures")
elseif(WIN32)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<$<CONFIG:Debug,RelWithDebInfo>:Embedded>")
    set(CMAKE_RC_FLAGS "/C65001")
    set(CMAKE_NINJA_CMCLDEPS_RC OFF)
endif()

# ==============================================================================
# PROJECT
# ==============================================================================

project(EVE
    VERSION "0.0.1"
    LANGUAGES C CXX
    DESCRIPTION "EVE Audio Plugin"
)

if(APPLE)
    enable_language(OBJC OBJCXX)
endif()

find_program(CAST_CCACHE ccache NO_CACHE REQUIRED)
get_property(CAST_LANGUAGES GLOBAL PROPERTY ENABLED_LANGUAGES)

foreach(CAST_LANGUAGE ${CAST_LANGUAGES})
    set(CMAKE_${CAST_LANGUAGE}_COMPILER_LAUNCHER "${CAST_CCACHE}")
endforeach()

set(CAST_FORMATS Standalone VST VST3 AU)
set(CAST_INSTALLER_FORMATS VST VST3 AU)

set(CAST_PLUGIN_FORMAT "" CACHE STRING "Plugin format")

if(CAST_PLUGIN_FORMAT)
    if(NOT CAST_PLUGIN_FORMAT IN_LIST CAST_FORMATS)
        message(FATAL_ERROR "CAST: plugin format ${CAST_PLUGIN_FORMAT} not in ${CAST_FORMATS}")
    endif()

    set(CAST_FORMATS ${CAST_PLUGIN_FORMAT})
    list(FILTER CAST_INSTALLER_FORMATS INCLUDE REGEX "^${CAST_PLUGIN_FORMAT}$")
endif()

message(STATUS "CAST: configuring ${PROJECT_NAME} ${PROJECT_VERSION}")

# ==============================================================================
# WARNINGS AND OPTIMIZATION — per-platform, per-configuration flag sets
# ==============================================================================

set(CMAKE_C_FLAGS_RELEASE "")
set(CMAKE_CXX_FLAGS_RELEASE "")
set(CMAKE_C_FLAGS_DEBUG "")
set(CMAKE_CXX_FLAGS_DEBUG "")

if(APPLE)
    set(CAST_COMPILE_FLAGS
-Wno-shadow;-Wno-unused-parameter;-Wno-float-equal;-Wno-sign-conversion;-Wno-switch-enum;-Wno-implicit-float-conversion;-Wno-macro-redefined;-Wno-nullability-completeness;-Wno-nullability-extension;-fno-strict-aliasing
    )
    set(CAST_RELEASE_COMPILE_FLAGS
-O3
    )
    set(CAST_RELEASE_LINK_FLAGS
-dead_strip
    )
    set(CAST_DEBUG_COMPILE_FLAGS
-O0;-g
    )
elseif(WIN32)
    set(CAST_COMPILE_FLAGS
-Wno-shadow;-Wno-unused-parameter;-Wno-float-equal;-Wno-sign-conversion;-Wno-switch-enum;-Wno-implicit-float-conversion;/wd4005;/wd4804
    )
    set(CAST_RELEASE_COMPILE_FLAGS
/clang:-O3
    )
    set(CAST_RELEASE_LINK_FLAGS
/OPT:REF;/OPT:ICF
    )
    set(CAST_DEBUG_COMPILE_FLAGS
    )
endif()

# ==============================================================================
# PATHS — sibling frameworks and SDKs, resolved once
# ==============================================================================

set(CAST_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
set(CAST_VULKAN_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../../Vulkan")

find_package(Threads REQUIRED)

# ==============================================================================
# MODULES — JAM framework modules
# ==============================================================================

add_library(jam_core INTERFACE)
file(GLOB _jam_mod_sources_jam_core CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_core/jam_core.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_core/jam_core_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_core/jam_core.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_core/jam_core_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_core/jam_core.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_core/jam_core_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_core)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_core INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_core INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_core INTERFACE
    JAM_MODULE_AVAILABLE_jam_core=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_events INTERFACE)
file(GLOB _jam_mod_sources_jam_events CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_events/jam_events.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_events/jam_events_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_events/jam_events.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_events/jam_events_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_events/jam_events.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_events/jam_events_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_events)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_events INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_events INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_events INTERFACE
    JAM_MODULE_AVAILABLE_jam_events=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_data_structures INTERFACE)
file(GLOB _jam_mod_sources_jam_data_structures CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_data_structures/jam_data_structures.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_data_structures/jam_data_structures_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_data_structures/jam_data_structures.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_data_structures/jam_data_structures_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_data_structures/jam_data_structures.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_data_structures/jam_data_structures_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_data_structures)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_data_structures INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_data_structures INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_data_structures INTERFACE
    JAM_MODULE_AVAILABLE_jam_data_structures=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_document INTERFACE)
file(GLOB _jam_mod_sources_jam_document CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_document/jam_document.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_document/jam_document_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_document/jam_document.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_document/jam_document_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_document/jam_document.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_document/jam_document_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_document)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_document INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_document INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_document INTERFACE
    JAM_MODULE_AVAILABLE_jam_document=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_web INTERFACE)
file(GLOB _jam_mod_sources_jam_web CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_web/jam_web.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_web/jam_web_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_web/jam_web.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_web/jam_web_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_web/jam_web.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_web/jam_web_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_web)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_web INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_web INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_web INTERFACE
    JAM_MODULE_AVAILABLE_jam_web=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_style INTERFACE)
file(GLOB _jam_mod_sources_jam_style CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_style/jam_style.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_style/jam_style_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_style/jam_style.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_style/jam_style_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_style/jam_style.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_style/jam_style_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_style)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_style INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_style INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_style INTERFACE
    JAM_MODULE_AVAILABLE_jam_style=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_audio_basics INTERFACE)
file(GLOB _jam_mod_sources_jam_audio_basics CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_basics/jam_audio_basics.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_basics/jam_audio_basics_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_basics/jam_audio_basics.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_basics/jam_audio_basics_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_basics/jam_audio_basics.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_basics/jam_audio_basics_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_audio_basics)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_audio_basics INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_audio_basics INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_audio_basics INTERFACE
    JAM_MODULE_AVAILABLE_jam_audio_basics=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_graphics INTERFACE)
file(GLOB _jam_mod_sources_jam_graphics CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_graphics/jam_graphics.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_graphics/jam_graphics_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_graphics/jam_graphics.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_graphics/jam_graphics_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_graphics/jam_graphics.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_graphics/jam_graphics_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_graphics)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_graphics INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_graphics INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_graphics INTERFACE
    JAM_MODULE_AVAILABLE_jam_graphics=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_gui_basics INTERFACE)
file(GLOB _jam_mod_sources_jam_gui_basics CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_gui_basics/jam_gui_basics.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_gui_basics/jam_gui_basics_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_gui_basics/jam_gui_basics.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_gui_basics/jam_gui_basics_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_gui_basics/jam_gui_basics.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_gui_basics/jam_gui_basics_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_gui_basics)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_gui_basics INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_gui_basics INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_gui_basics INTERFACE
    JAM_MODULE_AVAILABLE_jam_gui_basics=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_audio_devices INTERFACE)
file(GLOB _jam_mod_sources_jam_audio_devices CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_devices/jam_audio_devices.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_devices/jam_audio_devices_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_devices/jam_audio_devices.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_devices/jam_audio_devices_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_devices/jam_audio_devices.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_devices/jam_audio_devices_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_audio_devices)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_audio_devices INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_audio_devices INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_audio_devices INTERFACE
    JAM_MODULE_AVAILABLE_jam_audio_devices=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_audio_formats INTERFACE)
file(GLOB _jam_mod_sources_jam_audio_formats CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_formats/jam_audio_formats.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_formats/jam_audio_formats_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_formats/jam_audio_formats.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_formats/jam_audio_formats_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_formats/jam_audio_formats.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_formats/jam_audio_formats_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_audio_formats)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_audio_formats INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_audio_formats INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_audio_formats INTERFACE
    JAM_MODULE_AVAILABLE_jam_audio_formats=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_markdown INTERFACE)
file(GLOB _jam_mod_sources_jam_markdown CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_markdown/jam_markdown.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_markdown/jam_markdown_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_markdown/jam_markdown.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_markdown/jam_markdown_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_markdown/jam_markdown.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_markdown/jam_markdown_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_markdown)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_markdown INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_markdown INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_markdown INTERFACE
    JAM_MODULE_AVAILABLE_jam_markdown=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_audio_processors INTERFACE)
file(GLOB _jam_mod_sources_jam_audio_processors CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_processors/jam_audio_processors.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_processors/jam_audio_processors_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_processors/jam_audio_processors.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_processors/jam_audio_processors_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_processors/jam_audio_processors.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_processors/jam_audio_processors_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_audio_processors)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_audio_processors INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_audio_processors INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_audio_processors INTERFACE
    JAM_MODULE_AVAILABLE_jam_audio_processors=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_audio_utils INTERFACE)
file(GLOB _jam_mod_sources_jam_audio_utils CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_utils/jam_audio_utils.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_utils/jam_audio_utils_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_utils/jam_audio_utils.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_utils/jam_audio_utils_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_utils/jam_audio_utils.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_audio_utils/jam_audio_utils_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_audio_utils)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_audio_utils INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_audio_utils INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_audio_utils INTERFACE
    JAM_MODULE_AVAILABLE_jam_audio_utils=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_plugin_client INTERFACE)
file(GLOB _jam_mod_sources_jam_plugin_client CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_plugin_client/jam_plugin_client.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_plugin_client/jam_plugin_client_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_plugin_client/jam_plugin_client.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_plugin_client/jam_plugin_client_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_plugin_client/jam_plugin_client.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_plugin_client/jam_plugin_client_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_plugin_client)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_plugin_client INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_plugin_client INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_plugin_client INTERFACE
    JAM_MODULE_AVAILABLE_jam_plugin_client=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_debug INTERFACE)
file(GLOB _jam_mod_sources_jam_debug CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_debug/jam_debug.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_debug/jam_debug_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_debug/jam_debug.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_debug/jam_debug_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_debug/jam_debug.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_debug/jam_debug_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_debug)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_debug INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_debug INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_debug INTERFACE
    JAM_MODULE_AVAILABLE_jam_debug=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_dsp INTERFACE)
file(GLOB _jam_mod_sources_jam_dsp CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_dsp/jam_dsp.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_dsp/jam_dsp_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_dsp/jam_dsp.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_dsp/jam_dsp_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_dsp/jam_dsp.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_dsp/jam_dsp_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_dsp)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_dsp INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_dsp INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_dsp INTERFACE
    JAM_MODULE_AVAILABLE_jam_dsp=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_animation INTERFACE)
file(GLOB _jam_mod_sources_jam_animation CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_animation/jam_animation.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_animation/jam_animation_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_animation/jam_animation.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_animation/jam_animation_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_animation/jam_animation.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_animation/jam_animation_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_animation)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_animation INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_animation INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_animation INTERFACE
    JAM_MODULE_AVAILABLE_jam_animation=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_vulkan INTERFACE)
file(GLOB _jam_mod_sources_jam_vulkan CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_vulkan/jam_vulkan.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_vulkan/jam_vulkan_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_vulkan/jam_vulkan.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_vulkan/jam_vulkan_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_vulkan/jam_vulkan.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_vulkan/jam_vulkan_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_vulkan)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_vulkan INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_vulkan INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_vulkan INTERFACE
    JAM_MODULE_AVAILABLE_jam_vulkan=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_pdf INTERFACE)
file(GLOB _jam_mod_sources_jam_pdf CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_pdf/jam_pdf.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_pdf/jam_pdf_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_pdf/jam_pdf.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_pdf/jam_pdf_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_pdf/jam_pdf.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_pdf/jam_pdf_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_pdf)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_pdf INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_pdf INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_pdf INTERFACE
    JAM_MODULE_AVAILABLE_jam_pdf=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_mermaid_diagram INTERFACE)
file(GLOB _jam_mod_sources_jam_mermaid_diagram CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_mermaid_diagram/jam_mermaid_diagram.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_mermaid_diagram/jam_mermaid_diagram_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_mermaid_diagram/jam_mermaid_diagram.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_mermaid_diagram/jam_mermaid_diagram_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_mermaid_diagram/jam_mermaid_diagram.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_mermaid_diagram/jam_mermaid_diagram_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_mermaid_diagram)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_mermaid_diagram INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_mermaid_diagram INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_mermaid_diagram INTERFACE
    JAM_MODULE_AVAILABLE_jam_mermaid_diagram=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_terminal INTERFACE)
file(GLOB _jam_mod_sources_jam_terminal CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_terminal/jam_terminal.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_terminal/jam_terminal_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_terminal/jam_terminal.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_terminal/jam_terminal_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_terminal/jam_terminal.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_terminal/jam_terminal_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_terminal)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_terminal INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_terminal INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_terminal INTERFACE
    JAM_MODULE_AVAILABLE_jam_terminal=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_markdown_graphics INTERFACE)
file(GLOB _jam_mod_sources_jam_markdown_graphics CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_markdown_graphics/jam_markdown_graphics.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_markdown_graphics/jam_markdown_graphics_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_markdown_graphics/jam_markdown_graphics.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_markdown_graphics/jam_markdown_graphics_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_markdown_graphics/jam_markdown_graphics.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_markdown_graphics/jam_markdown_graphics_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_markdown_graphics)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_markdown_graphics INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_markdown_graphics INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_markdown_graphics INTERFACE
    JAM_MODULE_AVAILABLE_jam_markdown_graphics=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_fuzzy INTERFACE)
file(GLOB _jam_mod_sources_jam_fuzzy CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_fuzzy/jam_fuzzy.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_fuzzy/jam_fuzzy_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_fuzzy/jam_fuzzy.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_fuzzy/jam_fuzzy_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_fuzzy/jam_fuzzy.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_fuzzy/jam_fuzzy_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_fuzzy)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_fuzzy INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_fuzzy INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_fuzzy INTERFACE
    JAM_MODULE_AVAILABLE_jam_fuzzy=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_profiler INTERFACE)
file(GLOB _jam_mod_sources_jam_profiler CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_profiler/jam_profiler.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_profiler/jam_profiler_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_profiler/jam_profiler.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_profiler/jam_profiler_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_profiler/jam_profiler.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_profiler/jam_profiler_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_profiler)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_profiler INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_profiler INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_profiler INTERFACE
    JAM_MODULE_AVAILABLE_jam_profiler=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)

add_library(jam_finder INTERFACE)
file(GLOB _jam_mod_sources_jam_finder CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_finder/jam_finder.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_finder/jam_finder_*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_finder/jam_finder.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_finder/jam_finder_*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_finder/jam_finder.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/jam_finder/jam_finder_*.cpp")
foreach(_jam_mod_src IN LISTS _jam_mod_sources_jam_finder)
    if(APPLE)
        string(REGEX REPLACE "\\.cpp$" ".mm" _jam_mod_mm "${_jam_mod_src}")
        if(NOT "${_jam_mod_mm}" STREQUAL "${_jam_mod_src}" AND EXISTS "${_jam_mod_mm}")
            set(_jam_mod_src "${_jam_mod_mm}")
        endif()
    endif()
    target_sources(jam_finder INTERFACE "${_jam_mod_src}")
    set_source_files_properties("${_jam_mod_src}" PROPERTIES SKIP_PRECOMPILE_HEADERS ON)
    if("${_jam_mod_src}" MATCHES "\\.c$")
        set_source_files_properties("${_jam_mod_src}" PROPERTIES LANGUAGE C C_STANDARD 11 C_STANDARD_REQUIRED ON)
        if(MSVC AND NOT CMAKE_C_COMPILER_ID MATCHES "Clang")
            set_source_files_properties("${_jam_mod_src}" PROPERTIES COMPILE_OPTIONS "/experimental:c11atomics")
        endif()
    endif()
endforeach()
target_include_directories(jam_finder INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../jam")
target_compile_definitions(jam_finder INTERFACE
    JAM_MODULE_AVAILABLE_jam_finder=1
    $<$<NOT:$<CONFIG:Debug>>:NDEBUG=1>
)


target_link_libraries(jam_core              INTERFACE Threads::Threads)
target_link_libraries(jam_events            INTERFACE jam_core)
target_link_libraries(jam_data_structures   INTERFACE jam_core jam_events)
target_link_libraries(jam_document          INTERFACE jam_core)
target_link_libraries(jam_web               INTERFACE jam_core)
target_link_libraries(jam_style             INTERFACE jam_core)
target_link_libraries(jam_audio_basics      INTERFACE jam_core)
target_link_libraries(jam_graphics          INTERFACE jam_core jam_data_structures jam_events jam_style)
target_link_libraries(jam_gui_basics        INTERFACE jam_core jam_events jam_graphics jam_data_structures jam_style jam_document)
target_link_libraries(jam_audio_devices     INTERFACE jam_core jam_events jam_data_structures jam_audio_basics)
target_link_libraries(jam_audio_formats     INTERFACE jam_core jam_events jam_audio_basics)
target_link_libraries(jam_markdown          INTERFACE jam_core jam_document jam_web)
target_link_libraries(jam_audio_processors  INTERFACE jam_core jam_audio_basics jam_data_structures jam_gui_basics jam_markdown jam_style jam_web)
target_link_libraries(jam_audio_utils       INTERFACE jam_core jam_events jam_graphics jam_gui_basics jam_audio_basics jam_audio_devices jam_audio_formats jam_audio_processors)
target_link_libraries(jam_plugin_client     INTERFACE jam_core jam_events jam_gui_basics jam_audio_basics jam_audio_devices jam_audio_processors jam_audio_utils)
target_link_libraries(jam_debug             INTERFACE jam_core jam_events jam_data_structures jam_graphics jam_gui_basics jam_style)
target_link_libraries(jam_dsp               INTERFACE jam_core jam_events jam_audio_basics)
target_link_libraries(jam_animation         INTERFACE jam_core jam_events jam_graphics jam_gui_basics)
target_link_libraries(jam_vulkan            INTERFACE jam_core jam_events jam_graphics jam_data_structures)
target_link_libraries(jam_pdf               INTERFACE jam_core jam_data_structures jam_graphics)
target_link_libraries(jam_mermaid_diagram   INTERFACE jam_core jam_document jam_web)
target_link_libraries(jam_terminal          INTERFACE jam_core jam_events jam_data_structures)
target_link_libraries(jam_markdown_graphics INTERFACE jam_core jam_document jam_graphics jam_gui_basics jam_markdown jam_mermaid_diagram jam_style jam_terminal)
target_link_libraries(jam_fuzzy             INTERFACE jam_core)
target_link_libraries(jam_profiler          INTERFACE jam_core jam_markdown)
target_link_libraries(jam_finder            INTERFACE jam_core jam_gui_basics jam_fuzzy jam_markdown jam_markdown_graphics jam_style jam_terminal)

include("${CAST_MODULE_PATH}/generated/jam_Banner.cmake")

function(jam_link_module_libraries CAST_MODULE CAST_MODULE_FRAMEWORKS CAST_MODULE_WINDOWS_LIBS CAST_MODULE_LINUX_LIBS CAST_MODULE_SEARCH_PATHS)
    if(TARGET ${CAST_MODULE})
        string(REGEX MATCHALL "[^, \n]+" CAST_SEARCH_PATHS "${CAST_MODULE_SEARCH_PATHS}")
        list(TRANSFORM CAST_SEARCH_PATHS PREPEND "${CAST_MODULE_PATH}/${CAST_MODULE}/")
        target_include_directories(${CAST_MODULE} INTERFACE ${CAST_SEARCH_PATHS})

        if(APPLE)
            string(REGEX MATCHALL "[^, \n]+" CAST_LIBRARIES "${CAST_MODULE_FRAMEWORKS}")
            list(TRANSFORM CAST_LIBRARIES PREPEND "-framework ")
        elseif(WIN32)
            string(REGEX MATCHALL "[^, \n]+" CAST_LIBRARIES "${CAST_MODULE_WINDOWS_LIBS}")
        else()
            string(REGEX MATCHALL "[^, \n]+" CAST_LIBRARIES "${CAST_MODULE_LINUX_LIBS}")
        endif()

        target_link_libraries(${CAST_MODULE} INTERFACE ${CAST_LIBRARIES})
    endif()
endfunction()

jam_link_module_libraries(jam_animation              ""                                                                                 ""                                                               ""       "")
jam_link_module_libraries(jam_audio_basics           "Accelerate"                                                                       ""                                                               ""       "")
jam_link_module_libraries(jam_audio_devices          "CoreAudio, CoreMIDI, AudioToolbox, CoreFoundation"                                "ole32 winmm avrt ksuser dsound"                                 ""       "../sdk/ASIO")
jam_link_module_libraries(jam_audio_processors       "AudioToolbox, CoreAudio, CoreFoundation, CoreMIDI, Cocoa"                         "ole32 user32"                                                   "dl"     "../sdk/CLAP ../sdk/VST2 ../sdk/VST3")
jam_link_module_libraries(jam_audio_utils            "CoreAudioKit, DiscRecording, IOKit"                                               "winmm ole32"                                                    ""       "")
jam_link_module_libraries(jam_clap                   ""                                                                                 ""                                                               ""       "")
jam_link_module_libraries(jam_core                   "CoreFoundation, CoreServices, Foundation, IOKit, Security"                        "advapi32 shell32 ole32 shlwapi version ws2_32 iphlpapi winhttp" ""       "")
jam_link_module_libraries(jam_cryptography           "Security"                                                                         "bcrypt"                                                         ""       "")
jam_link_module_libraries(jam_data_structures        ""                                                                                 ""                                                               ""       "")
jam_link_module_libraries(jam_debug                  ""                                                                                 ""                                                               ""       "")
jam_link_module_libraries(jam_document               ""                                                                                 ""                                                               ""       "")
jam_link_module_libraries(jam_js                     ""                                                                                 ""                                                               ""       "")
jam_link_module_libraries(jam_dsp                    "Accelerate"                                                                       ""                                                               ""       "")
jam_link_module_libraries(jam_events                 "CoreFoundation, CoreServices"                                                     "user32 ws2_32 shell32 ole32"                                    ""       "")
jam_link_module_libraries(jam_finder                 ""                                                                                 ""                                                               ""       "")
jam_link_module_libraries(jam_fuzzy                  ""                                                                                 ""                                                               ""       "")
jam_link_module_libraries(jam_git                    ""                                                                                 ""                                                               ""       "")
jam_link_module_libraries(jam_graphics               "Accelerate, CoreText, CoreFoundation, CoreGraphics, ApplicationServices, ImageIO" "d2d1 dwrite windowscodecs shlwapi"                              ""       "fonts/freetype/include fonts/harfbuzz unicode/sheenbidi/Headers image_formats/zlib")
jam_link_module_libraries(jam_gui_basics             "Cocoa, CoreGraphics, QuartzCore, CoreVideo"                                       "dwmapi user32 imm32 gdi32 shell32 comdlg32 comctl32 ole32"      ""       "")
jam_link_module_libraries(jam_markdown               ""                                                                                 ""                                                               ""       "")
jam_link_module_libraries(jam_markdown_graphics      ""                                                                                 ""                                                               ""       "")
jam_link_module_libraries(jam_mermaid_diagram        ""                                                                                 ""                                                               ""       "")
jam_link_module_libraries(jam_model_context_protocol ""                                                                                 ""                                                               ""       "")
jam_link_module_libraries(jam_opentype               ""                                                                                 ""                                                               ""       "")
jam_link_module_libraries(jam_pdf                    ""                                                                                 ""                                                               ""       "")
jam_link_module_libraries(jam_plugin_client          "AudioToolbox, CoreAudio, CoreFoundation, Cocoa"                                   "ole32 user32 gdi32 shell32 comdlg32"                            ""       "../sdk/CLAP ../sdk/VST2 ../sdk/VST3 ../sdk/AAX/Interfaces ../sdk/AAX/Interfaces/ACF")
jam_link_module_libraries(jam_profiler               ""                                                                                 ""                                                               ""       "")
jam_link_module_libraries(jam_style                  ""                                                                                 ""                                                               ""       ".")
jam_link_module_libraries(jam_syntax_tree            ""                                                                                 ""                                                               ""       "")
jam_link_module_libraries(jam_terminal               ""                                                                                 ""                                                               ""       "")
jam_link_module_libraries(jam_tui                    ""                                                                                 ""                                                               ""       "")
jam_link_module_libraries(jam_vulkan                 "QuartzCore Metal IOSurface"                                                       "d3d11 dxgi dcomp"                                               "vulkan" "")
jam_link_module_libraries(jam_web                    ""                                                                                 ""                                                               ""       ".")
jam_link_module_libraries(jam_analytics              ""                                                                                 ""                                                               ""       "")
jam_link_module_libraries(jam_audio_formats          "AudioToolbox, CoreFoundation"                                                     "mfplat mfreadwrite mfuuid propsys ole32"                        ""       "")
jam_link_module_libraries(jam_box2d                  ""                                                                                 ""                                                               ""       "")
jam_link_module_libraries(jam_gui_extra              "Cocoa, UserNotifications"                                                         "shell32 ole32 oleaut32"                                         ""       "")
jam_link_module_libraries(jam_http                   ""                                                                                 ""                                                               ""       "")
jam_link_module_libraries(jam_midi_ci                ""                                                                                 ""                                                               ""       "")
jam_link_module_libraries(jam_osc                    ""                                                                                 ""                                                               ""       "")
jam_link_module_libraries(jam_video                  "AVFoundation, AVKit, CoreMedia, CoreVideo, QuartzCore"                            "mfplat mfreadwrite mfuuid strmiids ole32"                       ""       "")

message(STATUS "CAST: modules added from ${CAST_MODULE_PATH}")

# ==============================================================================
# TARGET — the plugin declaration
# ==============================================================================

set(CAST_BUNDLE_ID com.jreng.EVE)

if(CAST_PROFILE)
    string(APPEND CAST_BUNDLE_ID ".scout")
endif()

add_library(${PROJECT_NAME} STATIC)
set_target_properties(${PROJECT_NAME} PROPERTIES
    OUTPUT_NAME "EVE_SharedCode"
    POSITION_INDEPENDENT_CODE ON
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
    C_VISIBILITY_PRESET hidden
    CXX_VISIBILITY_PRESET hidden
    OBJC_VISIBILITY_PRESET hidden
    OBJCXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
)
target_compile_definitions(${PROJECT_NAME} PUBLIC
    JAM_BUILDING_SHARED_LIB=1
    $<$<CONFIG:Debug>:DEBUG=1>
    $<$<CONFIG:Debug>:_DEBUG=1>
)

target_sources(${PROJECT_NAME} PRIVATE
    Source/EVEProcessor.h               # jam::AudioProcessor plugin entry class declaration
    Source/EVEProcessor.cpp             # jam::AudioProcessor plugin entry, state serialization, createPluginFilter
    Source/EVETerminalProcessor.h       # Terminal processor class declaration
    Source/EVETerminalProcessor.cpp     # Terminal processor chain: clock, shell, engine ring, history and live lanes
    Source/TerminalMemoryTTY.h          # Replay TTY class declaration
    Source/TerminalMemoryTTY.cpp        # Replay TTY: records the shell output, then replays it from memory
    Source/ShellIntegration.h           # Shell integration class declaration
    Source/ShellIntegration.cpp         # Shell integration: scripts, start directory, shell arguments, environment
    Source/EVEView.h                    # Plugin editor class declaration, jam::PluginEditor
    Source/EVEView.cpp                  # Plugin editor — theme, component registry and view construction
    Source/generated/Identifiers.cpp    # Product identifier vocabulary definitions
    Source/generated/Files.cpp          # Product asset file name definitions
    Source/generated/PluginMetadata.cpp # Plugin metadata definition
)

if(MSVC)
    set_source_files_properties("${CAST_MODULE_PATH}/jam_graphics/jam_graphics_FreeType.cpp" PROPERTIES COMPILE_FLAGS "/wd4005 /wd4804")
else()
    set_source_files_properties("${CAST_MODULE_PATH}/jam_graphics/jam_graphics_FreeType.cpp" PROPERTIES COMPILE_FLAGS "-Wno-macro-redefined")
endif()
if(MSVC)
    set_source_files_properties("${CAST_MODULE_PATH}/jam_graphics/jam_graphics_FreeType.mm" PROPERTIES COMPILE_FLAGS "")
else()
    set_source_files_properties("${CAST_MODULE_PATH}/jam_graphics/jam_graphics_FreeType.mm" PROPERTIES COMPILE_FLAGS "-Wno-macro-redefined")
endif()
if(MSVC)
    set_source_files_properties("${CAST_MODULE_PATH}/jam_graphics/jam_graphics_HarfBuzz.cpp" PROPERTIES COMPILE_FLAGS "")
else()
    set_source_files_properties("${CAST_MODULE_PATH}/jam_graphics/jam_graphics_HarfBuzz.cpp" PROPERTIES COMPILE_FLAGS "-Wno-nontrivial-memcall")
endif()
if(MSVC)
    set_source_files_properties("${CAST_MODULE_PATH}/jam_vulkan/jam_vulkan.cpp" PROPERTIES COMPILE_FLAGS "")
else()
    set_source_files_properties("${CAST_MODULE_PATH}/jam_vulkan/jam_vulkan.cpp" PROPERTIES COMPILE_FLAGS "-Wno-nullability-completeness -Wno-nullability-extension -fno-strict-aliasing")
endif()
if(MSVC)
    set_source_files_properties("${CAST_MODULE_PATH}/jam_vulkan/jam_vulkan.mm" PROPERTIES COMPILE_FLAGS "")
else()
    set_source_files_properties("${CAST_MODULE_PATH}/jam_vulkan/jam_vulkan.mm" PROPERTIES COMPILE_FLAGS "-Wno-nullability-completeness -Wno-nullability-extension -fno-strict-aliasing")
endif()

set(CAST_HEADER_MODULES_${PROJECT_NAME}
jam_core
jam_events
jam_data_structures
jam_document
jam_web
jam_style
jam_audio_basics
jam_graphics
jam_gui_basics
jam_audio_devices
jam_audio_formats
jam_markdown
jam_audio_processors
jam_audio_utils
jam_plugin_client
jam_debug
jam_dsp
jam_animation
jam_vulkan
jam_pdf
jam_mermaid_diagram
jam_terminal
jam_markdown_graphics
jam_fuzzy
jam_profiler
jam_finder
)
set(CAST_HEADER_DIRECTORY_${PROJECT_NAME} "${CMAKE_CURRENT_BINARY_DIR}/jam_header_${PROJECT_NAME}")
set(CAST_HEADER_INCLUDES_${PROJECT_NAME} "")
foreach(CAST_HEADER_MODULE IN LISTS CAST_HEADER_MODULES_${PROJECT_NAME})
    string(APPEND CAST_HEADER_INCLUDES_${PROJECT_NAME} "#include <${CAST_HEADER_MODULE}/${CAST_HEADER_MODULE}.h>\n")
endforeach()
file(CONFIGURE
    OUTPUT "${CAST_HEADER_DIRECTORY_${PROJECT_NAME}}/jam.h"
    CONTENT "#pragma once\n\n${CAST_HEADER_INCLUDES_${PROJECT_NAME}}\n#if __has_include (<BinaryData.h>)\n#include <BinaryData.h>\n#endif\n"
    @ONLY
)
target_include_directories(${PROJECT_NAME} PRIVATE "${CAST_HEADER_DIRECTORY_${PROJECT_NAME}}")
target_precompile_headers(${PROJECT_NAME} PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:<jam.h$<ANGLE-R>>")
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    target_compile_options(${PROJECT_NAME} PRIVATE "SHELL:-Xclang -fno-pch-timestamp")
endif()

# ==============================================================================
# DEFINES — one call, platform and configuration routed by generator expression
# ==============================================================================

target_compile_definitions(${PROJECT_NAME} PUBLIC
    JAM_USING_OVERSAMPLING=0                                      # JAM oversampling feature
    JAM_USE_CUSTOM_PLUGIN_STANDALONE_APP=1                        # Custom JAM standalone app entry point
    VMA_VULKAN_VERSION=1002000                                    # Vulkan version for Vulkan Memory Allocator
    "CAST_CONFIG_DIRECTORY=.config/$<IF:$<CONFIG:Debug>,dev,end>" # Config root relative to home, by build type
    "$<$<PLATFORM_ID:Windows>:_CRT_SECURE_NO_WARNINGS=1>"         # C runtime deprecation warnings off
    "$<$<PLATFORM_ID:Windows>:WINVER=_WIN32_WINNT_WIN10>"         # Windows API version
    "$<$<PLATFORM_ID:Windows>:_WIN32_IE=0x0A00>"                  # Windows IE platform version
    "$<$<BOOL:${CAST_PROFILE}>:JAM_USING_PROFILER=1>"             # Profiler zones, profile builds only
    "$<$<BOOL:${CAST_REPLAY}>:EVE_USING_REPLAY=1>"                # Replay TTY, replay builds only
)

# ==============================================================================
# INCLUDES — project, generated, and vendored header roots
# ==============================================================================

target_include_directories(${PROJECT_NAME} PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/Source"           # Project source headers
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/generated" # Generated project headers
)

# ==============================================================================
# LINK — modules, then platform frameworks and loaders
# ==============================================================================

target_link_libraries(${PROJECT_NAME}
    PRIVATE
jam_core
jam_events
jam_data_structures
jam_document
jam_web
jam_style
jam_audio_basics
jam_graphics
jam_gui_basics
jam_audio_devices
jam_audio_formats
jam_markdown
jam_audio_processors
jam_audio_utils
jam_plugin_client
jam_debug
jam_dsp
jam_animation
jam_vulkan
jam_pdf
jam_mermaid_diagram
jam_terminal
jam_markdown_graphics
jam_fuzzy
jam_profiler
jam_finder
)

set(CAST_PLUGIN_PRODUCT_NAME "EVE")
set(CAST_PLUGIN_FORMATS
${CAST_FORMATS}
)
set(CAST_PLUGIN_MODULE_INFO "${CMAKE_CURRENT_SOURCE_DIR}/moduleinfo.json")

set(CAST_FORMAT_DEF_Standalone "JAM_PLUGIN_BUILD_STANDALONE=1")
set(CAST_FORMAT_DEF_VST3 "JAM_PLUGIN_BUILD_VST3=1")
set(CAST_FORMAT_DEF_VST "JAM_PLUGIN_BUILD_VST=1")
set(CAST_FORMAT_DEF_AU "JAM_PLUGIN_BUILD_AU=1")
set(CAST_FORMAT_DEF_CLAP "JAM_PLUGIN_BUILD_CLAP=1")
set(CAST_FORMAT_DEF_AAX "JAM_PLUGIN_BUILD_AAX=1")

set(CAST_FORMAT_BUNDLE_EXTENSION_VST3 "vst3")
set(CAST_FORMAT_BUNDLE_EXTENSION_VST "vst")
set(CAST_FORMAT_BUNDLE_EXTENSION_AU "component")
set(CAST_FORMAT_BUNDLE_EXTENSION_CLAP "clap")
set(CAST_FORMAT_BUNDLE_EXTENSION_AAX "aaxplugin")

set(CAST_FORMAT_PLIST_Standalone "${CMAKE_CURRENT_SOURCE_DIR}/Standalone-Info.plist")
set(CAST_FORMAT_PLIST_VST3 "${CMAKE_CURRENT_SOURCE_DIR}/Plugin-Info.plist")
set(CAST_FORMAT_PLIST_VST "${CMAKE_CURRENT_SOURCE_DIR}/Plugin-Info.plist")
set(CAST_FORMAT_PLIST_AU "${CMAKE_CURRENT_SOURCE_DIR}/AU-Info.plist")
set(CAST_FORMAT_PLIST_CLAP "${CMAKE_CURRENT_SOURCE_DIR}/Plugin-Info.plist")
set(CAST_FORMAT_PLIST_AAX "${CMAKE_CURRENT_SOURCE_DIR}/Plugin-Info.plist")

set(CAST_FORMAT_WIN_SUFFIX_VST3 ".vst3")
set(CAST_FORMAT_WIN_SUFFIX_VST ".dll")
set(CAST_FORMAT_WIN_SUFFIX_CLAP ".clap")
set(CAST_FORMAT_WIN_SUFFIX_AAX ".aaxplugin")

set(CAST_FORMAT_WIN_BUNDLES VST3 AAX)
set(CAST_FORMAT_WIN_ARCHITECTURE_VST3_x64 "x86_64-win")
set(CAST_FORMAT_WIN_ARCHITECTURE_VST3_ARM64 "arm64-win")
set(CAST_FORMAT_WIN_ARCHITECTURE_VST3_ARM64EC "arm64ec-win")
set(CAST_FORMAT_WIN_ARCHITECTURE_AAX_x64 "x64")

get_target_property(CAST_PLUGIN_CLIENT_SOURCES jam_plugin_client INTERFACE_SOURCES)

foreach(CAST_FORMAT IN LISTS CAST_PLUGIN_FORMATS)
    if(CAST_FORMAT STREQUAL "AU" AND NOT APPLE)
        continue()
    endif()

    if(CAST_FORMAT STREQUAL "AAX" AND NOT EXISTS "${CAST_MODULE_PATH}/sdk/AAX/Interfaces/AAX.h")
        message(FATAL_ERROR "CAST: AAX SDK not found at ${CAST_MODULE_PATH}/sdk/AAX")
    endif()

    set(CAST_PLUGIN_TARGET "${PROJECT_NAME}_${CAST_FORMAT}")

    if(CAST_FORMAT STREQUAL "Standalone")
        add_executable(${CAST_PLUGIN_TARGET} WIN32 MACOSX_BUNDLE)
        set(CAST_PLUGIN_PACKAGE_TYPE "APPL")
    else()
        add_library(${CAST_PLUGIN_TARGET} MODULE)
        set_target_properties(${CAST_PLUGIN_TARGET} PROPERTIES
            PREFIX ""
            BUNDLE_EXTENSION "${CAST_FORMAT_BUNDLE_EXTENSION_${CAST_FORMAT}}"
        )
        set(CAST_PLUGIN_PACKAGE_TYPE "BNDL")

        if(WIN32)
            set_target_properties(${CAST_PLUGIN_TARGET} PROPERTIES
                SUFFIX "${CAST_FORMAT_WIN_SUFFIX_${CAST_FORMAT}}"
            )
        endif()
    endif()

    set_target_properties(${CAST_PLUGIN_TARGET} PROPERTIES
        OUTPUT_NAME "${CAST_PLUGIN_PRODUCT_NAME}"
        PDB_NAME "${CAST_PLUGIN_TARGET}"
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
        C_VISIBILITY_PRESET hidden
        CXX_VISIBILITY_PRESET hidden
        OBJC_VISIBILITY_PRESET hidden
        OBJCXX_VISIBILITY_PRESET hidden
        VISIBILITY_INLINES_HIDDEN ON
    )

    if(WIN32 AND CAST_FORMAT IN_LIST CAST_FORMAT_WIN_BUNDLES)
        set(CAST_PLUGIN_ARCHITECTURE "${CAST_FORMAT_WIN_ARCHITECTURE_${CAST_FORMAT}_${CMAKE_CXX_COMPILER_ARCHITECTURE_ID}}")

        if("${CAST_PLUGIN_ARCHITECTURE}" STREQUAL "")
            message(FATAL_ERROR "CAST: ${CAST_FORMAT} has no bundle folder for ${CMAKE_CXX_COMPILER_ARCHITECTURE_ID}")
        endif()

        set(CAST_PLUGIN_BUNDLE_DIR "${CMAKE_BINARY_DIR}/${CAST_PLUGIN_PRODUCT_NAME}.${CAST_FORMAT_BUNDLE_EXTENSION_${CAST_FORMAT}}")
        set_target_properties(${CAST_PLUGIN_TARGET} PROPERTIES
            LIBRARY_OUTPUT_DIRECTORY "${CAST_PLUGIN_BUNDLE_DIR}/Contents/${CAST_PLUGIN_ARCHITECTURE}"
            RUNTIME_OUTPUT_DIRECTORY "${CAST_PLUGIN_BUNDLE_DIR}/Contents/${CAST_PLUGIN_ARCHITECTURE}"
        )
    endif()

    if(NOT CAST_EXECUTABLE)
        find_program(CAST_EXECUTABLE cast REQUIRED)
    endif()
    set(CAST_BUNDLE_TARGET "${CAST_PLUGIN_TARGET}")
    set(CAST_BUNDLE_DIR_${CAST_PLUGIN_TARGET} "${CMAKE_CURRENT_BINARY_DIR}/jam_bundle_${CAST_PLUGIN_TARGET}")
    file(MAKE_DIRECTORY "${CAST_BUNDLE_DIR_${CAST_PLUGIN_TARGET}}")
    set(CAST_BUNDLE_ICONS_${CAST_PLUGIN_TARGET}
    ${CMAKE_CURRENT_SOURCE_DIR}/Source/icons/end-icon.png
    )

    if(APPLE)
        set_target_properties(${CAST_PLUGIN_TARGET} PROPERTIES
            BUNDLE TRUE
            MACOSX_BUNDLE_INFO_PLIST "${CAST_FORMAT_PLIST_${CAST_FORMAT}}"
        )

        if(CAST_BUNDLE_ICONS_${CAST_PLUGIN_TARGET})
            set(CAST_BUNDLE_ICON_${CAST_PLUGIN_TARGET} "${CAST_BUNDLE_DIR_${CAST_PLUGIN_TARGET}}/EVE.icns")
            add_custom_command(
                OUTPUT "${CAST_BUNDLE_ICON_${CAST_PLUGIN_TARGET}}"
                COMMAND "${CAST_EXECUTABLE}" --icon "${CAST_BUNDLE_ICON_${CAST_PLUGIN_TARGET}}" ${CAST_BUNDLE_ICONS_${CAST_PLUGIN_TARGET}}
                DEPENDS ${CAST_BUNDLE_ICONS_${CAST_PLUGIN_TARGET}}
                COMMENT "CAST: icon (${CAST_PLUGIN_TARGET})"
                VERBATIM
            )
            set_source_files_properties("${CAST_BUNDLE_ICON_${CAST_PLUGIN_TARGET}}" PROPERTIES
                MACOSX_PACKAGE_LOCATION Resources
                GENERATED TRUE
            )
            target_sources(${CAST_PLUGIN_TARGET} PRIVATE "${CAST_BUNDLE_ICON_${CAST_PLUGIN_TARGET}}")
        endif()

        set(CAST_BUNDLE_PKGINFO_${CAST_PLUGIN_TARGET} "${CAST_BUNDLE_DIR_${CAST_PLUGIN_TARGET}}/PkgInfo")
        file(CONFIGURE
            OUTPUT "${CAST_BUNDLE_PKGINFO_${CAST_PLUGIN_TARGET}}"
            CONTENT "${CAST_PLUGIN_PACKAGE_TYPE}????"
            @ONLY
        )
        target_sources(${CAST_PLUGIN_TARGET} PRIVATE "${CAST_BUNDLE_PKGINFO_${CAST_PLUGIN_TARGET}}")
        set_source_files_properties("${CAST_BUNDLE_PKGINFO_${CAST_PLUGIN_TARGET}}" PROPERTIES HEADER_FILE_ONLY TRUE)
        add_custom_command(TARGET ${CAST_PLUGIN_TARGET} POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy "${CAST_BUNDLE_PKGINFO_${CAST_PLUGIN_TARGET}}" "$<TARGET_BUNDLE_CONTENT_DIR:${CAST_BUNDLE_TARGET}>/PkgInfo"
            VERBATIM
        )
    elseif(WIN32)
        if(CAST_BUNDLE_ICONS_${CAST_PLUGIN_TARGET})
            set(CAST_BUNDLE_ICON_${CAST_PLUGIN_TARGET} "${CAST_BUNDLE_DIR_${CAST_PLUGIN_TARGET}}/EVE.ico")
            add_custom_command(
                OUTPUT "${CAST_BUNDLE_ICON_${CAST_PLUGIN_TARGET}}"
                COMMAND "${CAST_EXECUTABLE}" --icon "${CAST_BUNDLE_ICON_${CAST_PLUGIN_TARGET}}" ${CAST_BUNDLE_ICONS_${CAST_PLUGIN_TARGET}}
                DEPENDS ${CAST_BUNDLE_ICONS_${CAST_PLUGIN_TARGET}}
                COMMENT "CAST: icon (${CAST_PLUGIN_TARGET})"
                VERBATIM
            )
            set_source_files_properties("${CAST_BUNDLE_ICON_${CAST_PLUGIN_TARGET}}" PROPERTIES
                HEADER_FILE_ONLY TRUE
                GENERATED TRUE
            )
            target_sources(${CAST_PLUGIN_TARGET} PRIVATE "${CAST_BUNDLE_ICON_${CAST_PLUGIN_TARGET}}")
        endif()

        if(NOT "${CMAKE_CURRENT_SOURCE_DIR}/EVE.rc" STREQUAL "")
            target_sources(${CAST_PLUGIN_TARGET} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/EVE.rc")
            target_include_directories(${CAST_PLUGIN_TARGET} PRIVATE "${CAST_BUNDLE_DIR_${CAST_PLUGIN_TARGET}}")
            if(CAST_BUNDLE_ICONS_${CAST_PLUGIN_TARGET})
                set_source_files_properties("${CMAKE_CURRENT_SOURCE_DIR}/EVE.rc" PROPERTIES OBJECT_DEPENDS "${CAST_BUNDLE_ICON_${CAST_PLUGIN_TARGET}}")
            endif()
        endif()
    endif()

    if(WIN32 AND CAST_FORMAT IN_LIST CAST_FORMAT_WIN_BUNDLES AND CAST_BUNDLE_ICON_${CAST_PLUGIN_TARGET})
        file(CONFIGURE
            OUTPUT "${CAST_PLUGIN_BUNDLE_DIR}/desktop.ini"
            CONTENT "[.ShellClassInfo]\nIconResource=Plugin.ico,0\nIconFile=Plugin.ico\nIconIndex=0\n"
            @ONLY
        )
        add_custom_command(TARGET ${CAST_PLUGIN_TARGET} POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy "${CAST_BUNDLE_ICON_${CAST_PLUGIN_TARGET}}" "${CAST_PLUGIN_BUNDLE_DIR}/Plugin.ico"
            COMMAND attrib +s "${CAST_PLUGIN_BUNDLE_DIR}/desktop.ini"
            COMMAND attrib +s "${CAST_PLUGIN_BUNDLE_DIR}"
            VERBATIM
        )
    endif()

    if(CAST_FORMAT STREQUAL "VST3" AND EXISTS "${CAST_PLUGIN_MODULE_INFO}")
        if(APPLE)
            add_custom_command(TARGET ${CAST_PLUGIN_TARGET} POST_BUILD
                COMMAND "${CMAKE_COMMAND}" -E make_directory "$<TARGET_BUNDLE_CONTENT_DIR:${CAST_PLUGIN_TARGET}>/Resources"
                COMMAND "${CMAKE_COMMAND}" -E copy "${CAST_PLUGIN_MODULE_INFO}" "$<TARGET_BUNDLE_CONTENT_DIR:${CAST_PLUGIN_TARGET}>/Resources/moduleinfo.json"
                VERBATIM
            )
        elseif(WIN32)
            add_custom_command(TARGET ${CAST_PLUGIN_TARGET} POST_BUILD
                COMMAND "${CMAKE_COMMAND}" -E make_directory "${CAST_PLUGIN_BUNDLE_DIR}/Contents/Resources"
                COMMAND "${CMAKE_COMMAND}" -E copy "${CAST_PLUGIN_MODULE_INFO}" "${CAST_PLUGIN_BUNDLE_DIR}/Contents/Resources/moduleinfo.json"
                VERBATIM
            )
        endif()
    endif()

    target_sources(${CAST_PLUGIN_TARGET} PRIVATE ${CAST_PLUGIN_CLIENT_SOURCES})
    target_include_directories(${CAST_PLUGIN_TARGET} PRIVATE
        $<TARGET_PROPERTY:${PROJECT_NAME},INCLUDE_DIRECTORIES>
    )
    target_compile_definitions(${CAST_PLUGIN_TARGET} PRIVATE
        ${CAST_FORMAT_DEF_${CAST_FORMAT}}
        $<TARGET_PROPERTY:${PROJECT_NAME},COMPILE_DEFINITIONS>
    )
    target_link_libraries(${CAST_PLUGIN_TARGET} PRIVATE ${PROJECT_NAME})
endforeach()

if(TARGET ${PROJECT_NAME}_Standalone)
    target_sources(${PROJECT_NAME}_Standalone PRIVATE
    Source/EVEStandaloneApp.h   # Standalone app class declaration, jam::ApplicationBase
    Source/EVEStandaloneApp.cpp # Standalone app: plugin state file in the user settings directory
    )

    set(CAST_HEADER_MODULES_${PROJECT_NAME}_Standalone
jam_core
jam_events
jam_data_structures
jam_document
jam_web
jam_style
jam_audio_basics
jam_graphics
jam_gui_basics
jam_audio_devices
jam_audio_formats
jam_markdown
jam_audio_processors
jam_audio_utils
jam_plugin_client
jam_debug
jam_dsp
jam_animation
jam_vulkan
jam_pdf
jam_mermaid_diagram
jam_terminal
jam_markdown_graphics
jam_fuzzy
jam_profiler
jam_finder
)
set(CAST_HEADER_DIRECTORY_${PROJECT_NAME}_Standalone "${CMAKE_CURRENT_BINARY_DIR}/jam_header_${PROJECT_NAME}_Standalone")
set(CAST_HEADER_INCLUDES_${PROJECT_NAME}_Standalone "")
foreach(CAST_HEADER_MODULE IN LISTS CAST_HEADER_MODULES_${PROJECT_NAME}_Standalone)
    string(APPEND CAST_HEADER_INCLUDES_${PROJECT_NAME}_Standalone "#include <${CAST_HEADER_MODULE}/${CAST_HEADER_MODULE}.h>\n")
endforeach()
file(CONFIGURE
    OUTPUT "${CAST_HEADER_DIRECTORY_${PROJECT_NAME}_Standalone}/jam.h"
    CONTENT "#pragma once\n\n${CAST_HEADER_INCLUDES_${PROJECT_NAME}_Standalone}\n#if __has_include (<BinaryData.h>)\n#include <BinaryData.h>\n#endif\n"
    @ONLY
)
target_include_directories(${PROJECT_NAME}_Standalone PRIVATE "${CAST_HEADER_DIRECTORY_${PROJECT_NAME}_Standalone}")
target_precompile_headers(${PROJECT_NAME}_Standalone PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:<jam.h$<ANGLE-R>>")
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    target_compile_options(${PROJECT_NAME}_Standalone PRIVATE "SHELL:-Xclang -fno-pch-timestamp")
endif()
endif()

if(APPLE)
    target_include_directories(${PROJECT_NAME} BEFORE PUBLIC "${CAST_VULKAN_PATH}/macOS/include")
    if(NOT TARGET moltenVK)
        add_library(moltenVK STATIC IMPORTED GLOBAL)
        set_target_properties(moltenVK PROPERTIES
            IMPORTED_LOCATION "${CAST_VULKAN_PATH}/macOS/lib/MoltenVK.xcframework/macos-arm64_x86_64/libMoltenVK.a"
            INTERFACE_INCLUDE_DIRECTORIES "${CAST_VULKAN_PATH}/macOS/include"
        )
    endif()
    target_link_libraries(${PROJECT_NAME} PUBLIC moltenVK "-framework IOKit" "-framework IOSurface")
elseif(WIN32)
    target_include_directories(${PROJECT_NAME} BEFORE PUBLIC "${CAST_VULKAN_PATH}/Include")
    find_library(CAST_VULKAN_LOADER_LIB vulkan-1
        PATHS "${CAST_VULKAN_PATH}/Lib"
        NO_DEFAULT_PATH
        REQUIRED)
    target_link_libraries(${PROJECT_NAME} PUBLIC "${CAST_VULKAN_LOADER_LIB}" dwmapi.lib user32.lib)
endif()

if(WIN32 AND CMAKE_BUILD_TYPE STREQUAL "Debug")
    find_file(CAST_VULKAN_VALIDATION_LAYER_MANIFEST VkLayer_khronos_validation.json
        PATHS "${CAST_VULKAN_PATH}/Bin"
        NO_DEFAULT_PATH
        REQUIRED)
    file(TO_NATIVE_PATH "${CAST_VULKAN_VALIDATION_LAYER_MANIFEST}" CAST_VULKAN_VALIDATION_LAYER_MANIFEST)

    execute_process(
        COMMAND reg query "HKLM\\SOFTWARE\\Khronos\\Vulkan\\ExplicitLayers" /v "${CAST_VULKAN_VALIDATION_LAYER_MANIFEST}"
        RESULT_VARIABLE CAST_VULKAN_VALIDATION_LAYER_RESULT
        OUTPUT_QUIET
        ERROR_QUIET
    )

    if(NOT CAST_VULKAN_VALIDATION_LAYER_RESULT EQUAL 0)
        execute_process(
            COMMAND sudo reg add "HKLM\\SOFTWARE\\Khronos\\Vulkan\\ExplicitLayers" /v "${CAST_VULKAN_VALIDATION_LAYER_MANIFEST}" /t REG_DWORD /d 0 /f
        )
        execute_process(
            COMMAND reg query "HKLM\\SOFTWARE\\Khronos\\Vulkan\\ExplicitLayers" /v "${CAST_VULKAN_VALIDATION_LAYER_MANIFEST}"
            RESULT_VARIABLE CAST_VULKAN_VALIDATION_LAYER_RESULT
            OUTPUT_QUIET
            ERROR_QUIET
        )

        if(NOT CAST_VULKAN_VALIDATION_LAYER_RESULT EQUAL 0)
            message(FATAL_ERROR "CAST: Vulkan validation layer not registered: ${CAST_VULKAN_VALIDATION_LAYER_MANIFEST}")
        endif()
    endif()
endif()

target_compile_options(${PROJECT_NAME} PRIVATE
    ${CAST_COMPILE_FLAGS}
    $<$<CONFIG:Release>:${CAST_RELEASE_COMPILE_FLAGS}>
    $<$<CONFIG:Debug>:${CAST_DEBUG_COMPILE_FLAGS}>
)

target_link_options(${PROJECT_NAME} PRIVATE
    $<$<CONFIG:Release>:${CAST_RELEASE_LINK_FLAGS}>
)

# ==============================================================================
# SHADERS — glslc compiles every Vulkan shader to spv, dependency-tracked
# ==============================================================================

if(APPLE)
    set(CAST_VULKAN_GLSLC "${CAST_VULKAN_PATH}/macOS/bin/glslc")
elseif(WIN32)
    set(CAST_VULKAN_GLSLC "${CAST_VULKAN_PATH}/Bin/glslc.exe")
endif()

if(NOT EXISTS "${CAST_VULKAN_GLSLC}")
    message(FATAL_ERROR "CAST: glslc not found at ${CAST_VULKAN_GLSLC}")
endif()

set(CAST_SHADER_INCLUDE_DIR "${CAST_MODULE_PATH}/resources/shaders")

file(GLOB_RECURSE CAST_SHADER_SOURCES CONFIGURE_DEPENDS
    "${CAST_MODULE_PATH}/resources/shaders/*.vert"
    "${CAST_MODULE_PATH}/resources/shaders/*.frag"
    "${CAST_MODULE_PATH}/resources/shaders/*.comp"
)

set(CAST_SHADER_SPV_DIR "${CMAKE_CURRENT_BINARY_DIR}/spv")
file(MAKE_DIRECTORY "${CAST_SHADER_SPV_DIR}")

set(CAST_SHADER_SPV_OUTPUTS "")
foreach(CAST_SHADER_SOURCE ${CAST_SHADER_SOURCES})
    get_filename_component(CAST_SHADER_NAME "${CAST_SHADER_SOURCE}" NAME)
    set(CAST_SHADER_SPV "${CAST_SHADER_SPV_DIR}/${CAST_SHADER_NAME}.spv")
    set(CAST_SHADER_DEPFILE "${CAST_SHADER_SPV}.d")
    list(APPEND CAST_SHADER_SPV_OUTPUTS "${CAST_SHADER_SPV}")
    add_custom_command(
        OUTPUT "${CAST_SHADER_SPV}"
        COMMAND "${CAST_VULKAN_GLSLC}"
                -I "${CAST_SHADER_INCLUDE_DIR}"
                -MD -MF "${CAST_SHADER_DEPFILE}"
                "${CAST_SHADER_SOURCE}" -o "${CAST_SHADER_SPV}"
        DEPENDS "${CAST_SHADER_SOURCE}"
        DEPFILE "${CAST_SHADER_DEPFILE}"
        COMMENT "glslc: ${CAST_SHADER_NAME} -> spv"
        VERBATIM
    )
endforeach()

set(CAST_SHADER_SPV_FILES ${CAST_SHADER_SPV_OUTPUTS})

# ==============================================================================
# RESOURCES — embedded binary data: shaders, fonts, layout
# ==============================================================================

file(GLOB CAST_LAYOUT_FILES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/layout/*.md"         # Component and parameter markdown tables
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/layout/*.css"        # View stylesheets
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/layout/*.html"       # Settings HTML layout
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/layout/*.svg"        # View layout graphics SVG
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/buttons/*.svg"       # Product SVG button states — normal, over, down
    "${CMAKE_CURRENT_SOURCE_DIR}/../jam/resources/svg/*.svg" # Shared JAM SVG icons
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/fonts/*.ttf"         # Bundled Display, DisplayMono, DisplaySans, DisplaySansMono, DisplaySerif, DisplaySerifMono, Nerd Font and Noto faces
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/shell/*"             # Shell integration hook scripts
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/windows/*.zip"       # MSYS2 and Cygwin pty helper archive, packed by cygwinPTY/
)

if(APPLE)
    set(CAST_PACK_folder "../end/Source/plugins")
elseif(WIN32)
    set(CAST_PACK_folder "../end/Source/plugins")
endif()
if(APPLE)
    set(CAST_PACK_format "zip")
elseif(WIN32)
    set(CAST_PACK_format "zip")
endif()
if(APPLE)
    set(CAST_PACK_platform "macOS")
elseif(WIN32)
    set(CAST_PACK_platform "Windows")
endif()

set(CAST_CYGWIN_PTY_FILES ${CAST_LAYOUT_FILES})
list(FILTER CAST_CYGWIN_PTY_FILES INCLUDE REGEX "[.]zip$")
list(FILTER CAST_LAYOUT_FILES EXCLUDE REGEX "[.]zip$")
list(FILTER CAST_CYGWIN_PTY_FILES INCLUDE REGEX " ${CAST_PACK_platform}[.]zip$")
list(LENGTH CAST_CYGWIN_PTY_FILES CAST_CYGWIN_PTY_COUNT)

if(WIN32 AND NOT CAST_CYGWIN_PTY_COUNT EQUAL 1)
    message(FATAL_ERROR "CAST: one pty helper archive for ${CAST_PACK_platform} expected in Source/windows, found: ${CAST_CYGWIN_PTY_FILES}")
endif()

list(APPEND CAST_LAYOUT_FILES ${CAST_CYGWIN_PTY_FILES})
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CAST_CYGWIN_PTY_FILES})

set(CAST_CYGWIN_PTY_HASH_CONCAT "")
foreach(CAST_CYGWIN_PTY_FILE ${CAST_CYGWIN_PTY_FILES})
    file(SHA256 "${CAST_CYGWIN_PTY_FILE}" CAST_CYGWIN_PTY_FILE_HASH)
    string(APPEND CAST_CYGWIN_PTY_HASH_CONCAT "${CAST_CYGWIN_PTY_FILE_HASH}")
endforeach()
string(SHA256 CAST_CYGWIN_PTY_HASH "${CAST_CYGWIN_PTY_HASH_CONCAT}")

set_source_files_properties("${CMAKE_CURRENT_SOURCE_DIR}/Source/ShellIntegration.cpp" PROPERTIES COMPILE_DEFINITIONS "CAST_CYGWIN_PTY_HASH=\"${CAST_CYGWIN_PTY_HASH}\"" SKIP_PRECOMPILE_HEADERS ON)

if(NOT CAST_EXECUTABLE)
    find_program(CAST_EXECUTABLE cast REQUIRED)
endif()
set(CAST_BINARY_DATA_DIR_${PROJECT_NAME}_BinaryData "${CMAKE_CURRENT_BINARY_DIR}/jam_binarydata_${PROJECT_NAME}_BinaryData")
add_custom_command(
    OUTPUT "${CAST_BINARY_DATA_DIR_${PROJECT_NAME}_BinaryData}/BinaryData.h" "${CAST_BINARY_DATA_DIR_${PROJECT_NAME}_BinaryData}/BinaryData.cpp"
    COMMAND "${CAST_EXECUTABLE}" --binary "${CAST_BINARY_DATA_DIR_${PROJECT_NAME}_BinaryData}" --namespace=BinaryData --header=BinaryData.h ${CAST_LAYOUT_FILES}
${CAST_SHADER_SPV_FILES}
    DEPENDS ${CAST_LAYOUT_FILES}
${CAST_SHADER_SPV_FILES}
    COMMENT "CAST: binary data (${PROJECT_NAME}_BinaryData)"
    VERBATIM
)
add_library(${PROJECT_NAME}_BinaryData STATIC "${CAST_BINARY_DATA_DIR_${PROJECT_NAME}_BinaryData}/BinaryData.cpp" "${CAST_BINARY_DATA_DIR_${PROJECT_NAME}_BinaryData}/BinaryData.h")
target_include_directories(${PROJECT_NAME}_BinaryData PUBLIC "${CAST_BINARY_DATA_DIR_${PROJECT_NAME}_BinaryData}")
target_link_libraries(${PROJECT_NAME} PUBLIC ${PROJECT_NAME}_BinaryData)

include(CheckIPOSupported)

if(CMAKE_BUILD_TYPE STREQUAL "Release")
    check_ipo_supported(RESULT CAST_IPO_SUPPORTED OUTPUT CAST_IPO_ERROR)

    if(CAST_IPO_SUPPORTED)
        set_target_properties(${PROJECT_NAME} PROPERTIES INTERPROCEDURAL_OPTIMIZATION ON)

        foreach(CAST_FORMAT ${CAST_FORMATS})
            if(TARGET ${PROJECT_NAME}_${CAST_FORMAT})
                set_target_properties(${PROJECT_NAME}_${CAST_FORMAT} PROPERTIES INTERPROCEDURAL_OPTIMIZATION ON)
            endif()
        endforeach()

        message(STATUS "CAST: LTO enabled")
    else()
        message(WARNING "CAST: LTO not supported — ${CAST_IPO_ERROR}")
    endif()
endif()

# ==============================================================================
# FORMATS — per-format warning flags
# ==============================================================================

foreach(CAST_FORMAT ${CAST_FORMATS})
    if(TARGET ${PROJECT_NAME}_${CAST_FORMAT})
        target_compile_options(${PROJECT_NAME}_${CAST_FORMAT} PRIVATE
            ${CAST_COMPILE_FLAGS}
            $<$<CONFIG:Release>:${CAST_RELEASE_COMPILE_FLAGS}>
            $<$<CONFIG:Debug>:${CAST_DEBUG_COMPILE_FLAGS}>
        )

        target_link_options(${PROJECT_NAME}_${CAST_FORMAT} PRIVATE
            $<$<CONFIG:Release>:${CAST_RELEASE_LINK_FLAGS}>
        )
    endif()
endforeach()

# ==============================================================================
# POST BUILD — sign, install, pack, all data-driven
# ==============================================================================

if(APPLE)
    set(CAST_INSTALL_DIRECTORY_Standalone "/Applications")
elseif(WIN32)
    set(CAST_INSTALL_DIRECTORY_Standalone [==[$PROGRAMFILES64\JRENG]==])
endif()
if(APPLE)
    set(CAST_INSTALL_DIRECTORY_VST "/Library/Audio/Plug-Ins/VST")
elseif(WIN32)
    set(CAST_INSTALL_DIRECTORY_VST [==[$PROGRAMFILES64\Steinberg\VstPlugins]==])
endif()
if(APPLE)
    set(CAST_INSTALL_DIRECTORY_VST3 "/Library/Audio/Plug-Ins/VST3")
elseif(WIN32)
    set(CAST_INSTALL_DIRECTORY_VST3 [==[$COMMONFILES64\VST3]==])
endif()
if(APPLE)
    set(CAST_INSTALL_DIRECTORY_AU "/Library/Audio/Plug-Ins/Components")
elseif(WIN32)
    set(CAST_INSTALL_DIRECTORY_AU [==[]==])
endif()

if(WIN32)
    foreach(CAST_FORMAT ${CAST_FORMATS})
        string(REPLACE "$PROGRAMFILES64" "$ENV{ProgramW6432}" CAST_INSTALL_DIRECTORY_${CAST_FORMAT} "${CAST_INSTALL_DIRECTORY_${CAST_FORMAT}}")
        string(REPLACE "$COMMONFILES64" "$ENV{CommonProgramW6432}" CAST_INSTALL_DIRECTORY_${CAST_FORMAT} "${CAST_INSTALL_DIRECTORY_${CAST_FORMAT}}")
        file(TO_CMAKE_PATH "${CAST_INSTALL_DIRECTORY_${CAST_FORMAT}}" CAST_INSTALL_DIRECTORY_${CAST_FORMAT})
    endforeach()
endif()

if(CAST_SIGNING_PROFILE STREQUAL "jreng")
    set(CAST_SIGNING_identity "Developer ID Application: Bayu Ardianto \\(9BDSN9TDX3\\)")
endif()
if(CAST_SIGNING_PROFILE STREQUAL "jreng")
    set(CAST_SIGNING_identityWindows "8274AC1EA9DEA10AEFF7FD683D5E2BC4B5FAAAF1")
endif()
if(CAST_SIGNING_PROFILE STREQUAL "jreng")
    set(CAST_SIGNING_certificateWindows "")
endif()
if(CAST_SIGNING_PROFILE STREQUAL "jreng")
    set(CAST_SIGNING_entitlementsPath "entitlements.plist")
endif()
if(CAST_SIGNING_PROFILE STREQUAL "jreng")
    set(CAST_SIGNING_edenAccount "bayu@jrengmusic.com")
endif()
if(CAST_SIGNING_PROFILE STREQUAL "jreng")
    set(CAST_SIGNING_edenPassword "")
endif()
if(CAST_SIGNING_PROFILE STREQUAL "jreng")
    set(CAST_SIGNING_wrapConfigGuid "4B0468E0-A60A-11F1-BA61-005056928F3B")
endif()
if(CAST_SIGNING_PROFILE STREQUAL "jreng")
    set(CAST_SIGNING_signArgumentsWindows "sign /sha1 ${CAST_SIGNING_identityWindows} /fd SHA256")
endif()
if(CAST_SIGNING_PROFILE STREQUAL "jreng")
    set(CAST_SIGNING_signFormatsWindows "")
endif()
if(CAST_SIGNING_PROFILE STREQUAL "jreng")
    set(CAST_SIGNING_signFormats "Standalone;VST;VST3;AU")
endif()
if(CAST_SIGNING_PROFILE STREQUAL "jreng")
    set(CAST_SIGNING_installFormats "VST;VST3;AU")
endif()

if(NOT "${CAST_SIGNING_edenPassword}" STREQUAL "")
    set(CAST_SIGNING_WRAPTOOL_ACCOUNT --account ${CAST_SIGNING_edenAccount} --password ${CAST_SIGNING_edenPassword})
else()
    set(CAST_SIGNING_WRAPTOOL_ACCOUNT --account ${CAST_SIGNING_edenAccount})
endif()
if(WIN32 AND CAST_SIGN AND CMAKE_BUILD_TYPE STREQUAL "Release")
    cmake_host_system_information(RESULT CAST_SIGNTOOL_KITS_ROOT QUERY WINDOWS_REGISTRY "HKLM/SOFTWARE/Microsoft/Windows Kits/Installed Roots" VALUE KitsRoot10 VIEW 64_32)
    file(GLOB CAST_SIGNTOOL_KITS_VERSIONS LIST_DIRECTORIES true "${CAST_SIGNTOOL_KITS_ROOT}bin/10.*")
    list(SORT CAST_SIGNTOOL_KITS_VERSIONS COMPARE NATURAL ORDER DESCENDING)
    find_program(CAST_SIGNTOOL signtool PATHS ${CAST_SIGNTOOL_KITS_VERSIONS} PATH_SUFFIXES x64 NO_DEFAULT_PATH NO_CACHE REQUIRED)
    file(TO_NATIVE_PATH "${CAST_SIGNTOOL}" CAST_SIGNTOOL)
    if(NOT "${CAST_SIGNING_certificateWindows}" STREQUAL "")
        set(CAST_SIGNING_WRAPTOOL_OPTIONS --signtool "${CAST_SIGNTOOL}" --explicitsigningoptions "${CAST_SIGNING_signArgumentsWindows}")
    else()
        set(CAST_SIGNING_WRAPTOOL_OPTIONS --signid "${CAST_SIGNING_identityWindows}")
    endif()
    separate_arguments(CAST_SIGNING_ARGUMENTS WINDOWS_COMMAND "${CAST_SIGNING_signArgumentsWindows}")
endif()

if(APPLE)
    foreach(CAST_FORMAT ${CAST_FORMATS})
        if(TARGET ${PROJECT_NAME}_${CAST_FORMAT})
            if(CMAKE_BUILD_TYPE STREQUAL "Release" AND CAST_SIGN)
                if(CAST_FORMAT STREQUAL "AAX")
                    add_custom_command(TARGET ${PROJECT_NAME}_${CAST_FORMAT} POST_BUILD
COMMAND wraptool sign --verbose ${CAST_SIGNING_WRAPTOOL_ACCOUNT} --wcguid ${CAST_SIGNING_wrapConfigGuid} --signid "${CAST_SIGNING_identity}" --in "$<TARGET_BUNDLE_DIR:${PROJECT_NAME}_${CAST_FORMAT}>" --out "$<TARGET_BUNDLE_DIR:${PROJECT_NAME}_${CAST_FORMAT}>" --autoinstall on
                        COMMENT "CAST: sign ${CAST_FORMAT}"
                        USES_TERMINAL
                    )
                elseif(CAST_FORMAT IN_LIST CAST_SIGNING_signFormats)
                    add_custom_command(TARGET ${PROJECT_NAME}_${CAST_FORMAT} POST_BUILD
COMMAND xattr -cr "$<TARGET_BUNDLE_DIR:${PROJECT_NAME}_${CAST_FORMAT}>"
COMMAND codesign --force --options runtime --entitlements "${CMAKE_SOURCE_DIR}/${CAST_SIGNING_entitlementsPath}" --sign "${CAST_SIGNING_identity}" "$<TARGET_BUNDLE_DIR:${PROJECT_NAME}_${CAST_FORMAT}>"
COMMAND codesign --verify --verbose "$<TARGET_BUNDLE_DIR:${PROJECT_NAME}_${CAST_FORMAT}>"
                        COMMENT "CAST: sign ${CAST_FORMAT}"
                    )
                endif()
            endif()

            if(NOT CAST_PROFILE AND CMAKE_BUILD_TYPE STREQUAL "Release" AND NOT CAST_PLUGIN_FORMAT AND CAST_INSTALL_DIRECTORY_${CAST_FORMAT} AND CAST_FORMAT IN_LIST CAST_SIGNING_installFormats)
                add_custom_command(TARGET ${PROJECT_NAME}_${CAST_FORMAT} POST_BUILD
COMMAND ${CMAKE_COMMAND} -E make_directory "${CAST_INSTALL_DIRECTORY_${CAST_FORMAT}}"
COMMAND ditto "$<TARGET_BUNDLE_DIR:${PROJECT_NAME}_${CAST_FORMAT}>" "${CAST_INSTALL_DIRECTORY_${CAST_FORMAT}}/$<TARGET_BUNDLE_DIR_NAME:${PROJECT_NAME}_${CAST_FORMAT}>"
                    COMMENT "CAST: install ${CAST_FORMAT}"
                )
            endif()
        endif()
    endforeach()
elseif(WIN32)
    foreach(CAST_FORMAT ${CAST_FORMATS})
        if(TARGET ${PROJECT_NAME}_${CAST_FORMAT})
            if(CMAKE_BUILD_TYPE STREQUAL "Release" AND CAST_SIGN)
                if(CAST_FORMAT STREQUAL "AAX")
                    add_custom_command(TARGET ${PROJECT_NAME}_${CAST_FORMAT} POST_BUILD
COMMAND wraptool sign --verbose ${CAST_SIGNING_WRAPTOOL_ACCOUNT} --wcguid ${CAST_SIGNING_wrapConfigGuid} ${CAST_SIGNING_WRAPTOOL_OPTIONS} --in "$<TARGET_FILE_DIR:${PROJECT_NAME}_${CAST_FORMAT}>/../.." --out "$<TARGET_FILE_DIR:${PROJECT_NAME}_${CAST_FORMAT}>/../.." --autoinstall on
                        COMMENT "CAST: sign ${CAST_FORMAT}"
                        VERBATIM
                        USES_TERMINAL
                    )
                elseif(CAST_FORMAT IN_LIST CAST_SIGNING_signFormatsWindows)
                    add_custom_command(TARGET ${PROJECT_NAME}_${CAST_FORMAT} POST_BUILD
COMMAND "${CAST_SIGNTOOL}" ${CAST_SIGNING_ARGUMENTS} "$<TARGET_FILE:${PROJECT_NAME}_${CAST_FORMAT}>"
                        COMMENT "CAST: sign ${CAST_FORMAT}"
                        VERBATIM
                        USES_TERMINAL
                    )
                endif()
            endif()

            if(NOT CAST_PROFILE AND CMAKE_BUILD_TYPE STREQUAL "Release" AND NOT CAST_PLUGIN_FORMAT AND CAST_INSTALL_DIRECTORY_${CAST_FORMAT} AND CAST_FORMAT IN_LIST CAST_SIGNING_installFormats)
                if(CAST_FORMAT STREQUAL "VST")
                    add_custom_command(TARGET ${PROJECT_NAME}_${CAST_FORMAT} POST_BUILD
COMMAND ${CMAKE_COMMAND} -E make_directory "${CAST_INSTALL_DIRECTORY_${CAST_FORMAT}}"
COMMAND sudo "${CMAKE_COMMAND}" -E copy "$<TARGET_FILE:${PROJECT_NAME}_${CAST_FORMAT}>" "${CAST_INSTALL_DIRECTORY_${CAST_FORMAT}}"
                        COMMENT "CAST: install ${CAST_FORMAT}"
                    )
                else()
                    add_custom_command(TARGET ${PROJECT_NAME}_${CAST_FORMAT} POST_BUILD
COMMAND ${CMAKE_COMMAND} -E make_directory "${CAST_INSTALL_DIRECTORY_${CAST_FORMAT}}"
COMMAND sudo "${CMAKE_COMMAND}" -E copy_directory "$<TARGET_FILE_DIR:${PROJECT_NAME}_${CAST_FORMAT}>/../.." "${CAST_INSTALL_DIRECTORY_${CAST_FORMAT}}/${CAST_PLUGIN_PRODUCT_NAME}.$<TARGET_PROPERTY:${PROJECT_NAME}_${CAST_FORMAT},BUNDLE_EXTENSION>"
                        COMMENT "CAST: install ${CAST_FORMAT}"
                    )
                endif()
            endif()
        endif()
    endforeach()
endif()


add_custom_target(post-build ALL)

foreach(CAST_FORMAT ${CAST_FORMATS})
    if(TARGET ${PROJECT_NAME}_${CAST_FORMAT})
        add_dependencies(post-build ${PROJECT_NAME}_${CAST_FORMAT})
    endif()
endforeach()

set(CAST_PACK_NAME "EVE v${PROJECT_VERSION} ${CAST_PACK_platform}")

if(CAST_PROFILE)
    string(APPEND CAST_PACK_NAME " scout")
endif()

set(CAST_PACK_ARCHIVE "${CMAKE_SOURCE_DIR}/${CAST_PACK_folder}/${CAST_PACK_NAME}.${CAST_PACK_format}")

if(CAST_PACK_format STREQUAL "zip")
    foreach(CAST_FORMAT ${CAST_INSTALLER_FORMATS})
        if(TARGET ${PROJECT_NAME}_${CAST_FORMAT})
            if(APPLE)
                list(APPEND CAST_PACK_ITEMS "$<TARGET_BUNDLE_DIR:${PROJECT_NAME}_${CAST_FORMAT}>")
            elseif(WIN32)
                if(CAST_FORMAT STREQUAL "VST3" OR CAST_FORMAT STREQUAL "AAX")
                    list(APPEND CAST_PACK_ITEMS "$<TARGET_FILE_DIR:${PROJECT_NAME}_${CAST_FORMAT}>/../..")
                else()
                    list(APPEND CAST_PACK_ITEMS "$<TARGET_FILE:${PROJECT_NAME}_${CAST_FORMAT}>")
                endif()
            endif()
        endif()
    endforeach()

    add_custom_command(TARGET post-build POST_BUILD
        COMMAND "${CAST_EXECUTABLE}" --pack "${CAST_PACK_ARCHIVE}" "${CAST_PACK_ITEMS}"
        COMMENT "CAST: pack ${CAST_PACK_ARCHIVE}"
        VERBATIM
        COMMAND_EXPAND_LISTS
        USES_TERMINAL
    )
endif()

# ==============================================================================
# DOCUMENTATION — doxygen XML of the project and of the module root
# ==============================================================================

find_package(Doxygen REQUIRED)

block()
    set(DOXYGEN_EXTRACT_ALL YES)
    set(DOXYGEN_EXTRACT_PRIVATE YES)
    set(DOXYGEN_EXTRACT_STATIC YES)
    set(DOXYGEN_JAVADOC_AUTOBRIEF YES)
    set(DOXYGEN_BUILTIN_STL_SUPPORT YES)
    set(DOXYGEN_GROUP_NESTED_COMPOUNDS YES)
    set(DOXYGEN_REFERENCED_BY_RELATION YES)
    set(DOXYGEN_REFERENCES_RELATION YES)
    set(DOXYGEN_EXCLUDE_SYMLINKS YES)
    set(DOXYGEN_GENERATE_HTML NO)
    set(DOXYGEN_GENERATE_XML YES)
    set(DOXYGEN_MACRO_EXPANSION YES)
    set(DOXYGEN_HAVE_DOT NO)
    set(DOXYGEN_QUIET YES)
    set(DOXYGEN_PREDEFINED
        DOXYGEN=1
        JAM_MAC=1
        JAM_WINDOWS=1
        JAM_LINUX=1
        JAM_API=
        JAM_CALLTYPE=
        JAM_CDECL=
        JAM_FORCE_INLINE=inline
        JAM_NO_INLINE=
        JAM_ANALYZER_NORETURN=
        "JAM_DECLARE_NON_COPYABLE(className)="
        "JAM_DECLARE_NON_MOVABLE(className)="
        JAM_VULKAN_RUNTIME_SHADER_COMPILER=1
    )

    block()
        set(DOXYGEN_PROJECT_NAME "JAM")
        set(DOXYGEN_PROJECT_BRIEF "JRENG Architectural Modules")
        set(DOXYGEN_OUTPUT_DIRECTORY "${CAST_MODULE_PATH}/docs")
        set(DOXYGEN_STRIP_FROM_PATH "${CAST_MODULE_PATH}")
        set(DOXYGEN_FILE_PATTERNS *.h *.mm)
        set(DOXYGEN_EXCLUDE_PATTERNS
            */Builds/*
            */.git/*
            */docs/*
            */.DS_Store
            */generated/*
            */sdk/*
            */freetype/*
            */harfbuzz/*
            */sheenbidi/*
            */zlib/*
            */pnglib/*
            */spv/*
            */clap/*
            */flac/*
            */oggvorbis/*
            */box2d/*
            */quickjs/*
        )
        set(DOXYGEN_EXCLUDE_SYMBOLS detail)
        set(DOXYGEN_EXTRACT_LOCAL_CLASSES NO)
        set(DOXYGEN_HIDE_FRIEND_COMPOUNDS YES)
        set(DOXYGEN_HIDE_IN_BODY_DOCS YES)
        set(DOXYGEN_CASE_SENSE_NAMES YES)
        set(DOXYGEN_SHOW_HEADERFILE NO)
        set(DOXYGEN_SHOW_INCLUDE_FILES NO)
        set(DOXYGEN_SORT_MEMBER_DOCS NO)
        set(DOXYGEN_SORT_GROUP_NAMES YES)
        set(DOXYGEN_GENERATE_TODOLIST NO)
        set(DOXYGEN_GENERATE_TESTLIST NO)
        set(DOXYGEN_GENERATE_BUGLIST NO)
        set(DOXYGEN_MAX_INITIALIZER_LINES 32)
        set(DOXYGEN_SHOW_NAMESPACES NO)
        set(DOXYGEN_IMPLICIT_DIR_DOCS NO)
        set(DOXYGEN_VERBATIM_HEADERS NO)
        set(DOXYGEN_XML_PROGRAMLISTING NO)
        set(DOXYGEN_GENERATE_TAGFILE "${CAST_MODULE_PATH}/docs/tagfile.xml")
        doxygen_add_docs(jam-doxygen "${CAST_MODULE_PATH}" COMMENT "CAST: jam doxygen")
    endblock()

    block()
        set(DOXYGEN_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/docs")
        set(DOXYGEN_STRIP_FROM_PATH "${PROJECT_SOURCE_DIR}/Source")
        set(DOXYGEN_FILE_PATTERNS *.h *.cpp *.mm)
        set(DOXYGEN_EXCLUDE_PATTERNS
            */Builds/*
            */.git/*
            */docs/*
            */.DS_Store
        )
        set(DOXYGEN_GENERATE_TAGFILE "${PROJECT_SOURCE_DIR}/docs/tagfile.xml")
        set(DOXYGEN_TAGFILES "${CAST_MODULE_PATH}/docs/tagfile.xml")
        doxygen_add_docs(doxygen "${PROJECT_SOURCE_DIR}/Source" COMMENT "CAST: doxygen")
    endblock()
endblock()

add_dependencies(doxygen jam-doxygen)

# ==============================================================================
# REPORT
# ==============================================================================

message(STATUS "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━")
message(STATUS "CAST: configuration complete")
message(STATUS "CAST: generator ${CMAKE_GENERATOR}")
message(STATUS "CAST: build directory ${CMAKE_BINARY_DIR}")
message(STATUS "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━")
