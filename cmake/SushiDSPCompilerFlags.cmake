# SushiDSPCompilerFlags.cmake
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# Optimization policy for the DSP core and everything that links it.
#
# Applied per target through sushidsp_apply_optimization_flags() so that every target
# carrying core code — the library, the product modules, the bench, the tests — compiles with
# the same ISA and inlining policy; mixing AVX2 and non-AVX2 objects that inline the same
# header code is a silent way to get two different answers from one function.
#
# Debug is left entirely alone. Release and RelWithDebInfo get:
#   - the toolchain's full optimizer (CMake's own /O2 or -O3 defaults are kept, not overridden);
#   - AVX2 + FMA code generation, behind SUSHIDSP_ENABLE_AVX2;
#   - link-time optimization when the toolchain supports it, behind SUSHIDSP_ENABLE_LTO,
#     so the per-sample stage calls across translation units can inline.
#
# Deliberately absent: -ffast-math / /fp:fast. Reassociation would move the regression
# snapshots and make the Newton residuals depend on the compiler.
#
# FMA contraction is pinned OFF in every configuration, for every compiler. Clang (and
# clang-cl) contract a*b+c into one fused multiply-add by default and MSVC does not, and the
# fused rounding is enough to move the Jcm800/TubeScreamer snapshots past their 1e-5
# tolerance -- the same float path has to come out of every toolchain, or a regression
# failure means "which compiler?" instead of "what changed?". Measured cost on Jcm800 with
# intel/llvm clang: none outside noise.

include(CheckIPOSupported)

option(SUSHIDSP_ENABLE_AVX2 "Compile optimized configurations for AVX2 + FMA" ON)
option(SUSHIDSP_ENABLE_LTO "Enable link-time optimization in optimized configurations" ON)

check_ipo_supported(RESULT _sushidsp_ipo_supported OUTPUT _sushidsp_ipo_message LANGUAGES CXX)
if(SUSHIDSP_ENABLE_LTO AND NOT _sushidsp_ipo_supported)
    message(STATUS "SushiDSP: LTO requested but unsupported by this toolchain: ${_sushidsp_ipo_message}")
endif()

# Clang emits LTO objects as LLVM bitcode, which the GNU linker cannot read without the LLVM
# gold plugin. On Linux, Clang LTO links with lld, or LTO is turned off.
set(_sushidsp_lto_link_option "")
if(SUSHIDSP_ENABLE_LTO AND _sushidsp_ipo_supported
   AND CMAKE_CXX_COMPILER_ID MATCHES "Clang"
   AND UNIX AND NOT APPLE)
    find_program(SUSHIDSP_LLD_LINKER NAMES ld.lld)
    if(SUSHIDSP_LLD_LINKER)
        set(_sushidsp_lto_link_option "-fuse-ld=lld")
    else()
        message(STATUS "SushiDSP: LTO turned off: Clang LTO needs ld.lld, which is not on PATH")
        set(_sushidsp_ipo_supported OFF)
    endif()
endif()

set(_sushidsp_optimized "$<OR:$<CONFIG:Release>,$<CONFIG:RelWithDebInfo>>")

function(sushidsp_apply_optimization_flags target)
    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        if(CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
            target_compile_options(${target} PRIVATE /clang:-ffp-contract=off)
        else()
            target_compile_options(${target} PRIVATE -ffp-contract=off)
        endif()
    elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        target_compile_options(${target} PRIVATE -ffp-contract=off)
    endif()
    if(SUSHIDSP_ENABLE_AVX2)
        if(MSVC)
            target_compile_options(${target} PRIVATE "$<${_sushidsp_optimized}:/arch:AVX2>")
        else()
            target_compile_options(${target} PRIVATE "$<${_sushidsp_optimized}:-mavx2;-mfma>")
        endif()
    endif()
    if(SUSHIDSP_ENABLE_LTO AND _sushidsp_ipo_supported)
        set_target_properties(${target} PROPERTIES
            INTERPROCEDURAL_OPTIMIZATION_RELEASE ON
            INTERPROCEDURAL_OPTIMIZATION_RELWITHDEBINFO ON)
        if(_sushidsp_lto_link_option)
            target_link_options(${target} PRIVATE
                "$<${_sushidsp_optimized}:${_sushidsp_lto_link_option}>")
        endif()
    endif()
endfunction()

# Sets the runtime and the debug information every configuration of the tree compiles with.
#
# Debug links what Release links: the release C runtime and no iterator debugging, so a Debug tree
# shares one heap and one iterator layout with the Release packages it imports (SushiLog,
# SushiProfiler). CMP0091 is NEW from cmake_minimum_required 3.15 on, so the runtime variable
# is read. Memory errors are the sanitizer trees' job.
#
# Debug is the development build: unoptimised, with line tables only, which give a stack trace its
# files and lines at a fraction of full debug information's compile memory, object size and link
# time. CMake states -g for Debug; the later -gline-tables-only overrides it.
#
# A macro, because the two variables must be set in the scope of the root build file.
macro(sushidsp_set_runtime_and_debug_info)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDLL")
    set(CMAKE_MAP_IMPORTED_CONFIG_DEBUG Release RelWithDebInfo MinSizeRel "")
    if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC" OR CMAKE_CXX_SIMULATE_ID STREQUAL "MSVC")
        add_compile_definitions("$<$<COMPILE_LANGUAGE:CXX>:_ITERATOR_DEBUG_LEVEL=0>")
    endif()
    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang" AND NOT CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
        add_compile_options("$<$<AND:$<CONFIG:Debug>,$<COMPILE_LANGUAGE:CXX>>:-gline-tables-only>")
    endif()
endmacro()
