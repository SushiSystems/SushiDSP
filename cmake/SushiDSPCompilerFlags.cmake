# SushiDSPCompilerFlags.cmake
# SushiDSP - https://github.com/SushiSystems/SushiDSP
# Copyright (c) 2026-present Mustafa Garip & Sushi Systems
# Licensed under the Apache License 2.0. See LICENSE.

# Optimization policy for the DSP core and everything that links it.
#
# Two distinct policies live here so each target opts into only what it needs:
#   - sushidsp_apply_optimization_flags(): numeric determinism (-ffp-contract=off) and AVX2 + FMA
#     code generation in Release/RelWithDebInfo, applied to libraries, products, benchmarks and
#     tests alike so floating-point rounding never differs between shipped code and regression tests.
#   - sushidsp_apply_lto(): interprocedural optimization in Release/RelWithDebInfo, applied only to
#     shipped libraries, applications, the CLAP plugin and benchmarks so the test binary does not
#     pay whole-program LTO link cost on every edit.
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
# gold plugin. sushi_build_policy() sets CMAKE_LINKER_TYPE LLD globally; if lld is absent on Linux,
# turn LTO off instead of emitting bitcode the fallback linker rejects.
set(_sushidsp_lto_link_option "")
if(SUSHIDSP_ENABLE_LTO AND _sushidsp_ipo_supported
   AND CMAKE_CXX_COMPILER_ID MATCHES "Clang"
   AND UNIX AND NOT APPLE
   AND NOT CMAKE_LINKER_TYPE STREQUAL "LLD")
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
endfunction()

function(sushidsp_apply_lto target)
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

# Compatibility shim: runtime ABI pinning and Debug line-tables-only debug information now live in
# SushiCore's sushi_pin_abi() and sushi_build_policy(), called from the root CMakeLists.txt.
macro(sushidsp_set_runtime_and_debug_info)
    sushi_build_policy()
    sushi_pin_abi()
endmacro()
