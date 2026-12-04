cmake_minimum_required(VERSION 3.16)
project(ghcd_plugins LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 11)

function(ghcd_add_plugin NAME)
    add_library(${NAME} SHARED ${ARGN})

    target_include_directories(${NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")

    set_target_properties(${NAME} PROPERTIES
        CXX_VISIBILITY_PRESET     hidden
        C_VISIBILITY_PRESET       hidden
        VISIBILITY_INLINES_HIDDEN ON
        LIBRARY_OUTPUT_DIRECTORY  "${CMAKE_CURRENT_SOURCE_DIR}/build"
        RUNTIME_OUTPUT_DIRECTORY  "${CMAKE_CURRENT_SOURCE_DIR}/build"
    )

    if(APPLE)
        set_target_properties(${NAME} PROPERTIES
            INSTALL_RPATH "@loader_path"
            BUILD_WITH_INSTALL_RPATH ON
        )
    endif()

    if(WIN32)
        set_target_properties(${NAME} PROPERTIES PREFIX "")
    endif()
endfunction()

ghcd_add_plugin(plugin_demo plugin_main.c)