/**************************************************************************/
/* program_engine.cpp                                                     */
/**************************************************************************/
/*                          This file is part of:                         */
/*                                SushiDSP                                */
/*                https://github.com/SushiSystems/SushiDSP                */
/*                         https://sushisystems.io                        */
/**************************************************************************/
/* Copyright (c) 2026-present Mustafa Garip & Sushi Systems               */
/*                                                                        */
/* Licensed under the Apache License, Version 2.0 (the "License"); you    */
/* may not use this file except in compliance with the License. You may   */
/* obtain a copy of the License at                                        */
/*                                                                        */
/*     https://www.apache.org/licenses/LICENSE-2.0                        */
/*                                                                        */
/* Unless required by applicable law or agreed to in writing, software    */
/* distributed under the License is distributed on an "AS IS" BASIS,      */
/* WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or        */
/* implied. See the License for the specific language governing           */
/* permissions and limitations under the License.                         */
/**************************************************************************/

/**
 * @file program_engine.cpp
 * @brief Implements the engine every program of the process is compiled and run by.
 * @author Mustafa Garip
 */

#include "program_engine.hpp"

#include <cstddef>

#include <SushiDSP/session/gear_runtime/program_abi.hpp>

namespace SushiDSP
{
    namespace
    {
        /// @brief Holds the native stack a program gets, well under what an audio thread has.
        constexpr std::size_t K_STACK_BYTES = 256u * 1024u;

        /// @brief Returns an engine that touches nothing of the process beside its own memory.
        wasm_engine_t* make_engine()
        {
            wasm_config_t* config = wasm_config_new();
            wasmtime_config_epoch_interruption_set(config, true);
            wasmtime_config_max_wasm_stack_set(config, K_STACK_BYTES);

            // The process keeps its own signal handlers.
            wasmtime_config_signals_based_traps_set(config, false);

            // A pool of compiler threads would outlive a plugin that its host unloads.
            wasmtime_config_parallel_compilation_set(config, false);

            wasmtime_config_memory_may_move_set(config, false);
            wasmtime_config_memory_reservation_set(config, ProgramAbi::K_MOST_MEMORY_BYTES);
            wasmtime_config_memory_guard_size_set(config, 0);

            // Collected objects would be allocated while a block renders.
            wasmtime_config_wasm_gc_set(config, false);
            wasmtime_config_wasm_function_references_set(config, false);
            wasmtime_config_wasm_exceptions_set(config, false);

            // One module sounds the same on every processor.
            wasmtime_config_wasm_relaxed_simd_deterministic_set(config, true);
            return wasm_engine_new_with_config(config);
        }
    } // namespace

    ProgramEngine::ProgramEngine() : engine_(make_engine()), clock_(*engine_)
    {
    }

    wasm_engine_t& ProgramEngine::get() const noexcept
    {
        return *engine_;
    }
} // namespace SushiDSP
