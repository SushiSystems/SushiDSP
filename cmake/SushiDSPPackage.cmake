# SushiDSPPackage.cmake
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# The binary package: what `sd package` installs from a built tree and archives with CPack. It
# holds the rig host at its root, the CLAP plugin under plugin/, and the libraries, assets and
# licence texts both need. docs/design/SUSHIDSP/README.md says why a tree may be refused.

include(FetchContent)

# Turns off, in a distribution build, what an archive may not hold: the Steinberg ASIO SDK, whose
# licence asks for a signed agreement first, the profiler, which would tie the plugin to a second library, and the search for
# installed copies of the libraries that are linked in. A macro, so the settings reach the caller.
macro(sushidsp_apply_distribution)
    if(SUSHIDSP_DISTRIBUTION)
        set(SUSHIDSP_BUILD_STEINBERG_ASIO OFF)
        set(SD_ENABLE_PROFILER OFF)
        foreach(package IN ITEMS SDL2 glfw3 imgui nlohmann_json)
            set(CMAKE_DISABLE_FIND_PACKAGE_${package} ON)
        endforeach()
    endif()
endmacro()

# Records one reason why the archive of this tree may not be handed out.
function(_sushidsp_add_package_obstacle reason)
    set_property(GLOBAL APPEND PROPERTY SUSHIDSP_PACKAGE_OBSTACLES "${reason}")
endfunction()

# Installs the licence text of one component as licenses/<name>.txt.
function(_sushidsp_install_licence name file)
    if(EXISTS "${file}")
        install(FILES "${file}" DESTINATION licenses RENAME "${name}.txt")
    else()
        _sushidsp_add_package_obstacle("the licence text of ${name} was not found")
    endif()
endfunction()

# Installs the licence text of a component FetchContent fetched. An installed copy, which only a
# tree that is no distribution takes, brings none.
function(_sushidsp_install_fetched_licence name content file)
    FetchContent_GetProperties(${content} SOURCE_DIR folder POPULATED populated)
    if(populated)
        _sushidsp_install_licence(${name} "${folder}/${file}")
    elseif(SUSHIDSP_DISTRIBUTION)
        _sushidsp_add_package_obstacle("${name} was not fetched at its pinned version")
    endif()
endfunction()

# Installs the Visual C++ runtime from the redist folder of the toolchain, found through the
# environment `sd` configures in and remembered in the cache.
function(_sushidsp_install_visual_cpp_runtime)
    set(found "")
    if(DEFINED ENV{VCToolsRedistDir})
        file(GLOB found LIST_DIRECTORIES TRUE "$ENV{VCToolsRedistDir}/x64/Microsoft.VC*.CRT")
    endif()
    set(SUSHIDSP_VISUAL_CPP_RUNTIME_DIR "${found}" CACHE PATH
        "Folder of the Visual C++ runtime DLLs a package ships")
    foreach(name IN ITEMS msvcp140.dll vcruntime140.dll vcruntime140_1.dll)
        if(EXISTS "${SUSHIDSP_VISUAL_CPP_RUNTIME_DIR}/${name}")
            install(FILES "${SUSHIDSP_VISUAL_CPP_RUNTIME_DIR}/${name}" DESTINATION .)
        else()
            _sushidsp_add_package_obstacle(
                "${name} was not found; SUSHIDSP_VISUAL_CPP_RUNTIME_DIR names its folder")
        endif()
    endforeach()
endfunction()

# Installs the rig host, the shared libraries it loads and the assets it reads beside itself.
function(_sushidsp_install_host)
    if(NOT TARGET sushidsp_host_gui)
        _sushidsp_add_package_obstacle("it has no rig host")
        return()
    endif()
    install(TARGETS sushidsp_host_gui RUNTIME DESTINATION .)
    install(DIRECTORY "${PROJECT_SOURCE_DIR}/assets/" DESTINATION assets)
    if(WIN32)
        install(FILES $<TARGET_RUNTIME_DLLS:sushidsp_host_gui> DESTINATION .)
        _sushidsp_install_visual_cpp_runtime()
    else()
        set_target_properties(sushidsp_host_gui PROPERTIES INSTALL_RPATH "$ORIGIN/lib")
        install(IMPORTED_RUNTIME_ARTIFACTS SushiLog::SushiLog LIBRARY DESTINATION lib)
    endif()
    _sushidsp_install_fetched_licence(SDL SDL2 LICENSE.txt)
    _sushidsp_install_fetched_licence(GLFW glfw LICENSE.md)
    _sushidsp_install_fetched_licence(Dear_ImGui imgui LICENSE.txt)
    _sushidsp_install_licence(dr_libs "${PROJECT_SOURCE_DIR}/third_party/dr_libs/LICENSE.txt")
    if(SUSHIDSP_LAME_AVAILABLE)
        _sushidsp_install_fetched_licence(LAME lame COPYING)
    endif()
    if(TARGET cwASIO::lib)
        _sushidsp_install_fetched_licence(cwASIO cwasio LICENSE)
    endif()
endfunction()

# Installs the CLAP plugin as one file: a plugin host searches its own folders, not the plugin's.
function(_sushidsp_install_plugin)
    if(NOT TARGET sushidsp_clap)
        _sushidsp_add_package_obstacle("it has no plugin")
        return()
    endif()
    install(TARGETS sushidsp_clap LIBRARY DESTINATION plugin)
    _sushidsp_install_fetched_licence(CLAP clap LICENSE)
endfunction()

# Writes the CPack configuration of the tree. That of a tree with an obstacle names each one and
# stops, so no archive of it is made.
function(_sushidsp_configure_archive)
    get_property(obstacles GLOBAL PROPERTY SUSHIDSP_PACKAGE_OBSTACLES)
    if(obstacles)
        list(JOIN obstacles "\n  - " SUSHIDSP_PACKAGE_OBSTACLE_LINES)
        configure_file("${PROJECT_SOURCE_DIR}/cmake/refused_package.cmake.in"
            "${PROJECT_BINARY_DIR}/CPackConfig.cmake" @ONLY)
        return()
    endif()
    set(CPACK_PACKAGE_NAME "SushiDSP")
    set(CPACK_PACKAGE_VENDOR "Sushi Systems")
    set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
    set(CPACK_PACKAGE_FILE_NAME
        "SushiDSP-${PROJECT_VERSION}-${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}")
    set(CPACK_PACKAGE_DIRECTORY "${PROJECT_BINARY_DIR}/packages")
    set(CPACK_PACKAGE_CHECKSUM SHA256)
    if(WIN32)
        set(CPACK_GENERATOR ZIP)
    else()
        set(CPACK_GENERATOR TGZ)
    endif()
    include(CPack)
endfunction()

# Adds the install rules and the archive of the binary package. Called once, after every product.
function(sushidsp_add_package)
    if(NOT CMAKE_BUILD_TYPE STREQUAL "Release")
        _sushidsp_add_package_obstacle("it is a ${CMAKE_BUILD_TYPE} build")
    endif()
    if(NOT SUSHIDSP_DISTRIBUTION)
        _sushidsp_add_package_obstacle(
            "SUSHIDSP_DISTRIBUTION is off, so it may hold the Steinberg ASIO SDK, the profiler or a library of unknown version")
    endif()
    _sushidsp_install_host()
    _sushidsp_install_plugin()
    install(FILES "${PROJECT_SOURCE_DIR}/LICENSE" "${PROJECT_SOURCE_DIR}/NOTICE.md" DESTINATION .)
    _sushidsp_install_licence(Apache-2.0
        "${PROJECT_SOURCE_DIR}/third_party/licenses/Apache-2.0.txt")
    _sushidsp_install_fetched_licence(nlohmann_json json LICENSE.MIT)
    _sushidsp_install_fetched_licence(Wasmtime wasmtime LICENSE)
    _sushidsp_configure_archive()
endfunction()
