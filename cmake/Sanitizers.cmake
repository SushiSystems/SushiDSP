# Sanitizers.cmake
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# Opt-in sanitizer instrumentation for the project's own targets.
#
# Applied per target through sushidsp_apply_sanitizers(), beside each call of
# sushidsp_apply_optimization_flags(): every module library, the allocation trap and the test
# program. A global add_compile_options()/add_link_options() would leak the instrumentation into
# the vendored SDL2/glfw/imgui sources pulled in through FetchContent_MakeAvailable() and into
# the embedded ASIO SDK, code not built for consistent instrumentation.
#
# SUSHIDSP_SANITIZE is empty by default. `address` builds with AddressSanitizer and
# UndefinedBehaviorSanitizer, `thread` with ThreadSanitizer; `sd build --sanitize` sets it.
# The two cannot share a build. On a compiler other than Clang or GCC the function is a
# deliberate no-op, so MSVC builds are untouched.

set(SUSHIDSP_SANITIZE "" CACHE STRING "Sanitizer build: empty, address (ASan+UBSan) or thread (TSan)")
set_property(CACHE SUSHIDSP_SANITIZE PROPERTY STRINGS "" address thread)

set(_sushidsp_mapped_sanitize "")
if(SUSHIDSP_SANITIZE STREQUAL "address")
    set(_sushidsp_mapped_sanitize "address,undefined")
elseif(SUSHIDSP_SANITIZE STREQUAL "thread")
    set(_sushidsp_mapped_sanitize "thread")
elseif(NOT SUSHIDSP_SANITIZE STREQUAL "")
    message(FATAL_ERROR "SUSHIDSP_SANITIZE is '${SUSHIDSP_SANITIZE}'; it must be empty, address or thread")
endif()

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU"
   AND NOT MSVC
   AND NOT CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
    set(SUSHIDSP_CORE_SANITIZE "${_sushidsp_mapped_sanitize}" CACHE INTERNAL "" FORCE)
    sushi_sanitizers(sushidsp OPTION SUSHIDSP_CORE_SANITIZE)
endif()

function(sushidsp_apply_sanitizers target)
    if(TARGET sushidsp_sanitizers)
        target_link_libraries(${target} PRIVATE sushidsp_sanitizers)
    endif()
endfunction()
