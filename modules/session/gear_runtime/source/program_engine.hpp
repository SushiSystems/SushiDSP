/**************************************************************************/
/* program_engine.hpp                                                     */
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
 * @file program_engine.hpp
 * @brief Declares the engine every program of the process is compiled and run by.
 * @author Mustafa Garip
 */

#pragma once

#include <wasmtime.h>

#include "engine_clock.hpp"
#include "wasmtime_handles.hpp"

namespace SushiDSP
{
    /// @brief A Wasmtime engine set up for code of unknown origin on an audio thread, and its
    /// clock. Its programs hold it, so its thread ends with the last of them. Any thread.
    class ProgramEngine final
    {
        public:
            /// @brief Starts the engine and its clock.
            ProgramEngine();

            /// @brief Returns Wasmtime's engine.
            wasm_engine_t& get() const noexcept;

        private:
            WasmtimeOwned<wasm_engine_t> engine_;
            EngineClock clock_;
    };
} // namespace SushiDSP
