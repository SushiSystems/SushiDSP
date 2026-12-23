# CMakeLists.txt
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

sushidsp_require_same_tier_edge(device core)
sushidsp_require_same_tier_edge(device audio_format)
sushidsp_require_same_tier_edge(device log)
sushidsp_require_same_tier_edge(device profile)

add_library(sushi_dsp_device INTERFACE)
add_library(SushiDSP::sushi_dsp_device ALIAS sushi_dsp_device)
target_include_directories(sushi_dsp_device INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_link_libraries(sushi_dsp_device INTERFACE SushiDSP::sushi_dsp_core SushiDSP::sushi_dsp_audio_format
    SushiDSP::sushi_dsp_log SushiDSP::sushi_dsp_profile)

# Built only when its option is on; sushidsp_fetch_sdl2() provides SDL2.
if(SUSHIDSP_BUILD_SDL2)
    add_library(sushi_dsp_sdl2 STATIC
        source/sdl2_audio_device.cpp
    )
    add_library(SushiDSP::sushi_dsp_sdl2 ALIAS sushi_dsp_sdl2)
    sushidsp_apply_optimization_flags(sushi_dsp_sdl2)
    sushidsp_apply_lto(sushi_dsp_sdl2)
    sushidsp_apply_warning_flags(sushi_dsp_sdl2)
    sushidsp_apply_sanitizers(sushi_dsp_sdl2)
    target_include_directories(sushi_dsp_sdl2 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/source)
    target_link_libraries(sushi_dsp_sdl2 PUBLIC SushiDSP::sushi_dsp PRIVATE sushidsp_sdl2_library)
endif()

# The ASIO device, which names no ASIO library, so it is built and tested on every platform. What
# opens a real driver is a backend below: with none, make_asio_backends() returns an empty list.
add_library(sushi_dsp_asio STATIC
    source/asio_audio_device.cpp
    source/asio_backends.cpp
    source/asio_callback_router.cpp
    source/asio_driver_catalogue.cpp
)
add_library(SushiDSP::sushi_dsp_asio ALIAS sushi_dsp_asio)
sushidsp_apply_optimization_flags(sushi_dsp_asio)
sushidsp_apply_lto(sushi_dsp_asio)
sushidsp_apply_warning_flags(sushi_dsp_asio)
sushidsp_apply_sanitizers(sushi_dsp_asio)
target_include_directories(sushi_dsp_asio PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/source)
target_link_libraries(sushi_dsp_asio PUBLIC SushiDSP::sushi_dsp)

# The backend over cwASIO, which sushidsp_fetch_cwasio() provides on Windows.
if(TARGET cwASIO::lib)
    target_sources(sushi_dsp_asio PRIVATE source/cwasio_backend.cpp)
    target_compile_definitions(sushi_dsp_asio PRIVATE SUSHIDSP_HAVE_CWASIO=1)
    target_link_libraries(sushi_dsp_asio PRIVATE cwASIO::lib ole32)
    set(SUSHIDSP_ASIO_AVAILABLE ON PARENT_SCOPE)
endif()

# The backend over the Steinberg SDK, for a developer who has put one at ASIO_SDK_DIR.
if(SUSHIDSP_BUILD_ASIO AND SUSHIDSP_BUILD_STEINBERG_ASIO AND WIN32 AND EXISTS "${ASIO_SDK_DIR}/common/asio.h")
    target_sources(sushi_dsp_asio PRIVATE
        source/steinberg_asio_backend.cpp
        ${ASIO_SDK_DIR}/common/asio.cpp
        ${ASIO_SDK_DIR}/host/asiodrivers.cpp
        ${ASIO_SDK_DIR}/host/pc/asiolist.cpp
    )
    target_compile_definitions(sushi_dsp_asio PRIVATE SUSHIDSP_HAVE_STEINBERG_ASIO=1)
    target_include_directories(sushi_dsp_asio PRIVATE
        ${ASIO_SDK_DIR}/common ${ASIO_SDK_DIR}/host ${ASIO_SDK_DIR}/host/pc
    )
    target_link_libraries(sushi_dsp_asio PRIVATE ole32 oleaut32)
    message(STATUS "ASIO SDK found at ${ASIO_SDK_DIR} - its backend is built beside cwASIO's")
    set(SUSHIDSP_ASIO_AVAILABLE ON PARENT_SCOPE)
endif()
