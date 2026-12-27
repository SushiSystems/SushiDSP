/**************************************************************************/
/* wasmtime_handles.cpp                                                   */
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
 * @file wasmtime_handles.cpp
 * @brief Implements who owns what Wasmtime hands over.
 * @author Mustafa Garip
 */

#include "wasmtime_handles.hpp"

#include <cstddef>

namespace SushiDSP
{
    namespace
    {
        /// @brief Returns the last line of a message, where Wasmtime writes the first cause, and
        /// frees the message.
        std::string last_line(wasm_byte_vec_t& message)
        {
            std::string text(message.data, message.size);
            wasm_byte_vec_delete(&message);
            const std::size_t end = text.find_last_not_of(std::string(" \n\r\0", 4));
            text.resize(end == std::string::npos ? 0 : end + 1);
            const std::size_t line = text.find_last_of('\n');
            text.erase(0, line == std::string::npos ? 0 : line + 1);
            text.erase(0, text.find_first_not_of(' '));
            return text;
        }
    } // namespace

    void WasmtimeDeleter::operator()(wasm_engine_t* engine) const noexcept
    {
        wasm_engine_delete(engine);
    }

    void WasmtimeDeleter::operator()(wasmtime_module_t* module) const noexcept
    {
        wasmtime_module_delete(module);
    }

    void WasmtimeDeleter::operator()(wasmtime_store_t* store) const noexcept
    {
        wasmtime_store_delete(store);
    }

    void WasmtimeDeleter::operator()(wasmtime_error_t* error) const noexcept
    {
        wasmtime_error_delete(error);
    }

    void WasmtimeDeleter::operator()(wasm_trap_t* trap) const noexcept
    {
        wasm_trap_delete(trap);
    }

    std::string cause_of(const wasmtime_error_t& error)
    {
        wasm_byte_vec_t message;
        wasmtime_error_message(&error, &message);
        return last_line(message);
    }

    std::string cause_of(const wasm_trap_t& trap)
    {
        wasm_byte_vec_t message;
        wasm_trap_message(&trap, &message);
        return last_line(message);
    }
} // namespace SushiDSP
