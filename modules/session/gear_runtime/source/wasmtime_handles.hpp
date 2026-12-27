/**************************************************************************/
/* wasmtime_handles.hpp                                                   */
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
 * @file wasmtime_handles.hpp
 * @brief Declares who owns what Wasmtime hands over, and reads what went wrong out of it.
 * @author Mustafa Garip
 */

#pragma once

#include <memory>
#include <string>

#include <wasmtime.h>

namespace SushiDSP
{
    /// @brief Gives back what Wasmtime handed over.
    struct WasmtimeDeleter
    {
            /// @brief Gives back an engine.
            void operator()(wasm_engine_t* engine) const noexcept;

            /// @brief Gives back a compiled module.
            void operator()(wasmtime_module_t* module) const noexcept;

            /// @brief Gives back a store and every instance in it.
            void operator()(wasmtime_store_t* store) const noexcept;

            /// @brief Gives back an error.
            void operator()(wasmtime_error_t* error) const noexcept;

            /// @brief Gives back a trap.
            void operator()(wasm_trap_t* trap) const noexcept;
    };

    /// @brief Owns one object of Wasmtime's.
    template <typename Object> using WasmtimeOwned = std::unique_ptr<Object, WasmtimeDeleter>;

    /// @brief Returns the cause an error names, on one line.
    [[nodiscard]] std::string cause_of(const wasmtime_error_t& error);

    /// @brief Returns the cause a trap names, on one line.
    [[nodiscard]] std::string cause_of(const wasm_trap_t& trap);
} // namespace SushiDSP
