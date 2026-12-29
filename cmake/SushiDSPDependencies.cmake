# SushiDSPDependencies.cmake
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# Finds the installed packages and fetches the third-party libraries the products need. Each
# function provides one dependency; the root build file and cmake/SushiDSPProducts.cmake call them.
# A fetched project is EXCLUDE_FROM_ALL, which keeps its install rules out of `sd ship`, and a
# copy that merely lies on PATH, such as a conda one, is never taken for an installed package.

include(FetchContent)

# Finds SushiLog, the one logger of the process. The CLI builds or reuses its package and passes
# SushiLog_DIR; nothing is built in this tree and nothing is downloaded.
function(sushidsp_find_log)
    find_package(SushiLog CONFIG REQUIRED)
    message(STATUS "Found SushiLog ${SushiLog_VERSION}: ${SushiLog_DIR}")
endfunction()

# Checks SD_PROFILE_LEVEL and, with SD_ENABLE_PROFILER on, finds SushiProfiler, which the zones
# and counters of foundation/profile record into. The CLI builds or reuses its package and passes
# SushiProfiler_DIR. With the option off no SushiProfiler header is included and every zone
# compiles to nothing.
function(sushidsp_find_profiler)
    if(NOT SD_PROFILE_LEVEL MATCHES "^[0-3]$")
        message(FATAL_ERROR "SD_PROFILE_LEVEL is '${SD_PROFILE_LEVEL}'; it must be 0, 1, 2 or 3")
    endif()
    if(SD_ENABLE_PROFILER)
        find_package(SushiProfiler CONFIG REQUIRED)
        message(STATUS "Found SushiProfiler ${SushiProfiler_VERSION}: ${SushiProfiler_DIR}")
    endif()
endfunction()

# Puts the cmake folder of the installed sushicore package on CMAKE_MODULE_PATH, where
# include(SushiBuild) looks. The CLI passes the folder itself; a configure from
# CMakePresets.json asks the Python interpreter's sushicore for it, so no machine path is kept.
function(sushidsp_find_sushicore_modules)
    foreach(folder IN LISTS CMAKE_MODULE_PATH)
        if(EXISTS "${folder}/SushiBuild.cmake")
            return()
        endif()
    endforeach()
    find_package(Python 3.11 QUIET COMPONENTS Interpreter)
    if(NOT Python_Interpreter_FOUND)
        message(FATAL_ERROR "include(SushiBuild) needs the sushicore package, and no "
                            "Python 3.11 interpreter was found to ask for its cmake folder")
    endif()
    execute_process(
        COMMAND "${Python_EXECUTABLE}" -c
                "import sushicore.cmake_modules as m; print(m.K_CMAKE_MODULES.as_posix())"
        OUTPUT_VARIABLE folder
        ERROR_VARIABLE error
        RESULT_VARIABLE result
        OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(NOT result EQUAL 0 OR NOT EXISTS "${folder}/SushiBuild.cmake")
        message(FATAL_ERROR "${Python_EXECUTABLE} has no sushicore package with "
                            "SushiBuild.cmake; install the CLI with pip install -e ./cli. "
                            "${error}")
    endif()
    message(STATUS "Found the sushicore CMake modules: ${folder}")
    set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} "${folder}" PARENT_SCOPE)
endfunction()

# Provides SDL2 through sushidsp_sdl2_library when SUSHIDSP_BUILD_SDL2 is on: uses the installed
# package (vcpkg or system) first and falls back to FetchContent when absent.
function(sushidsp_fetch_sdl2)
    if(NOT SUSHIDSP_BUILD_SDL2)
        return()
    endif()
    find_package(SDL2 CONFIG QUIET NO_SYSTEM_ENVIRONMENT_PATH)
    # The shared library comes first: a static one defines the Wayland protocol symbols GLFW also does.
    if(TARGET SDL2::SDL2)
        add_library(sushidsp_sdl2_library INTERFACE)
        target_link_libraries(sushidsp_sdl2_library INTERFACE SDL2::SDL2)
        message(STATUS "Found SDL2: ${SDL2_DIR}")
        return()
    elseif(TARGET SDL2::SDL2-static)
        add_library(sushidsp_sdl2_library INTERFACE)
        target_link_libraries(sushidsp_sdl2_library INTERFACE SDL2::SDL2-static)
        message(STATUS "Found SDL2 (static): ${SDL2_DIR}")
        return()
    endif()
    FetchContent_Declare(
        SDL2
        GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
        GIT_TAG release-2.32.10
        EXCLUDE_FROM_ALL
    )
    set(SDL_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL_STATIC ON CACHE BOOL "" FORCE)
    set(SDL_TEST OFF CACHE BOOL "" FORCE)
    set(SDL_WAYLAND OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(SDL2)
    add_library(sushidsp_sdl2_library INTERFACE)
    target_link_libraries(sushidsp_sdl2_library INTERFACE SDL2-static)
endfunction()

# Provides cwASIO::lib, an MIT-licensed implementation of the ASIO driver interface, on Windows when
# SUSHIDSP_BUILD_ASIO is on. The project makes no releases, so a commit is pinned.
function(sushidsp_fetch_cwasio)
    if(NOT WIN32 OR NOT SUSHIDSP_BUILD_ASIO)
        return()
    endif()
    FetchContent_Declare(
        cwasio
        GIT_REPOSITORY https://github.com/s13n/cwASIO.git
        GIT_TAG        a7f1080f3b38df6cd750ffc042f883a24d17ad5d
        EXCLUDE_FROM_ALL
        SYSTEM
    )
    FetchContent_MakeAvailable(cwasio)
endfunction()

# Provides nlohmann::json, which the tests need whatever SUSHIDSP_BUILD_GUI says:
# tests/CMakeLists.txt links it and compiles applications/host_gui/{RigController,Preset}.cpp.
# The installed package is the first choice (cli/sushistack.deps.toml declares it, so
# `hub install` and `sd setup` provide it); the fetch is the fallback for a machine that has none.
function(sushidsp_provide_json)
    find_package(nlohmann_json 3.11 CONFIG QUIET NO_SYSTEM_ENVIRONMENT_PATH)
    if(nlohmann_json_FOUND)
        return()
    endif()
    FetchContent_Declare(
        json
        GIT_REPOSITORY https://github.com/nlohmann/json.git
        GIT_TAG        v3.12.0
        EXCLUDE_FROM_ALL
    )
    set(JSON_BuildTests OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(json)
endfunction()

# Provides GLFW and Dear ImGui (with GLFW and OpenGL 3 backends) through the imgui target:
# prefers prebuilt packages (vcpkg or system) and falls back to FetchContent when absent.
function(sushidsp_fetch_imgui)
    find_package(imgui 1.92 CONFIG QUIET NO_SYSTEM_ENVIRONMENT_PATH)
    if(TARGET imgui::imgui)
        get_target_property(_sd_imgui_incs imgui::imgui INTERFACE_INCLUDE_DIRECTORIES)
        set(_sd_imgui_has_backends FALSE)
        foreach(_sd_inc IN LISTS _sd_imgui_incs)
            if(EXISTS "${_sd_inc}/imgui_impl_glfw.h" AND EXISTS "${_sd_inc}/imgui_impl_opengl3.h")
                set(_sd_imgui_has_backends TRUE)
                break()
            endif()
        endforeach()
        if(_sd_imgui_has_backends)
            add_library(imgui INTERFACE)
            target_link_libraries(imgui INTERFACE imgui::imgui)
            message(STATUS "Found Dear ImGui (with GLFW and OpenGL3 backends): ${imgui_DIR}")
            return()
        endif()
    endif()

    find_package(glfw3 CONFIG QUIET NO_SYSTEM_ENVIRONMENT_PATH)
    if(NOT TARGET glfw)
        FetchContent_Declare(
            glfw
            GIT_REPOSITORY https://github.com/glfw/glfw.git
            GIT_TAG        3.5.1
            EXCLUDE_FROM_ALL
        )
        set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
        set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
        set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(glfw)
    else()
        message(STATUS "Found GLFW: ${glfw3_DIR}")
    endif()

    FetchContent_Declare(
        imgui
        GIT_REPOSITORY https://github.com/ocornut/imgui.git
        GIT_TAG        v1.93.1
    )
    FetchContent_MakeAvailable(imgui)

    add_library(imgui STATIC
        ${imgui_SOURCE_DIR}/imgui.cpp
        ${imgui_SOURCE_DIR}/imgui_draw.cpp
        ${imgui_SOURCE_DIR}/imgui_tables.cpp
        ${imgui_SOURCE_DIR}/imgui_widgets.cpp
        ${imgui_SOURCE_DIR}/imgui_demo.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
    )
    target_include_directories(imgui PUBLIC
        ${imgui_SOURCE_DIR}
        ${imgui_SOURCE_DIR}/backends
    )
    target_link_libraries(imgui PUBLIC glfw)
endfunction()

# Provides wasmtime, the engine modules/session/gear_runtime runs people's programs in, from the
# archive its project publishes. The static library is linked, since the plugin is one file.
function(sushidsp_fetch_wasmtime)
    if(NOT CMAKE_SYSTEM_PROCESSOR MATCHES "^(AMD64|x86_64)$")
        message(FATAL_ERROR "SushiDSP is built for x86-64, and this is ${CMAKE_SYSTEM_PROCESSOR}")
    endif()
    set(version v52.0.1)
    if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
        set(archive wasmtime-${version}-x86_64-windows-c-api.zip)
        set(hash 18fea985003c81a45cbd63d705d0009f53ec01675dce560dc8701db0ff020c02)
        set(library lib/wasmtime.lib)
        set(system_libraries ws2_32 advapi32 userenv ntdll shell32 ole32 bcrypt)
    elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        set(archive wasmtime-${version}-x86_64-linux-c-api.tar.xz)
        set(hash a700878350b2bd6ac51396504acb7c5ef89817dd8e72f9e8a7be5888396c65e2)
        set(library lib/libwasmtime.a)
        find_package(Threads REQUIRED)
        set(system_libraries Threads::Threads ${CMAKE_DL_LIBS} m)
    else()
        message(FATAL_ERROR "SushiDSP is built for Windows and Linux, not ${CMAKE_SYSTEM_NAME}")
    endif()
    FetchContent_Declare(
        wasmtime
        URL      https://github.com/bytecodealliance/wasmtime/releases/download/${version}/${archive}
        URL_HASH SHA256=${hash}
    )
    FetchContent_MakeAvailable(wasmtime)
    add_library(wasmtime STATIC IMPORTED GLOBAL)
    set_target_properties(wasmtime PROPERTIES
        IMPORTED_LOCATION "${wasmtime_SOURCE_DIR}/${library}"
        INTERFACE_INCLUDE_DIRECTORIES "${wasmtime_SOURCE_DIR}/include"
        INTERFACE_COMPILE_DEFINITIONS "WASM_API_EXTERN=;WASI_API_EXTERN="
        INTERFACE_LINK_LIBRARIES "${system_libraries}"
    )
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        # The plugin shares its process with other plugins, so it exports none of the engine's names.
        target_link_options(wasmtime INTERFACE "LINKER:--exclude-libs,libwasmtime.a")
    endif()
endfunction()

# Fetches CLAP, which is headers only, MIT, and private to applications/plugin.
function(sushidsp_fetch_clap)
    FetchContent_Declare(
        clap
        GIT_REPOSITORY https://github.com/free-audio/clap.git
        GIT_TAG        1.2.11
        EXCLUDE_FROM_ALL
    )
    FetchContent_MakeAvailable(clap)
endfunction()
