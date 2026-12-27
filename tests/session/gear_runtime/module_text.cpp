/**************************************************************************/
/* module_text.cpp                                                        */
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
 * @file module_text.cpp
 * @brief Implements small programs written in the text form of WebAssembly.
 * @author Mustafa Garip
 */

#include "module_text.hpp"

#include <stdexcept>

#include <wasmtime.h>

namespace TestSupport
{
    namespace
    {
        /// @brief Returns the bytes of a module written as text.
        std::string bytes_of(const std::string& text)
        {
            wasm_byte_vec_t module;
            if (wasmtime_error_t* error = wasmtime_wat2wasm(text.data(), text.size(), &module))
            {
                wasm_byte_vec_t message;
                wasmtime_error_message(error, &message);
                const std::string why(message.data, message.size);
                wasm_byte_vec_delete(&message);
                wasmtime_error_delete(error);
                throw std::runtime_error(why);
            }
            std::string bytes(module.data, module.size);
            wasm_byte_vec_delete(&module);
            return bytes;
        }
    } // namespace

    std::string ModuleText::compiled() const
    {
        return bytes_of(
            "(module " + imports + memory + "(data (i32.const 0) \"" + id +
            "\\00\")"
            "(data (i32.const 64) \"" +
            label +
            "\\00\")"
            "(data (i32.const 128) \"" +
            unit +
            "\\00\")"
            "(global $gain (mut f32) (f32.const 0))"
            "(global $rate (mut f64) (f64.const 0))"
            "(global $heard (mut f32) (f32.const 0))"
            "(func (export \"sushidsp_abi\") (result i32) " +
            abi +
            ")"
            "(func (export \"sushidsp_oversampling\") (result i32) " +
            oversampling +
            ")"
            "(func (export \"sushidsp_knob_count\") (result i32) " +
            knob_count +
            ")"
            "(func (export \"sushidsp_knob_text\") (param i32 i32) (result i32)"
            "  local.get 1 i32.const 64 i32.mul)"
            "(func (export \"sushidsp_knob_value\") (param i32 i32) (result f32)"
            "  f32.const 10"
            "  f32.const " +
            start +
            " f32.const 0 local.get 1 i32.const 2 i32.eq select"
            "  local.get 1 i32.const 1 i32.eq select)"
            "(func (export \"sushidsp_prepare\") (param $rate f64) (result i32)"
            "  local.get $rate global.set $rate " +
            prepare +
            ")"
            "(func (export \"sushidsp_set_knob\") (param i32 f32) local.get 1 global.set $gain)"
            "(func $multiply (param $samples i32) (local $at i32)"
            "  block $done loop $next"
            "    local.get $at local.get $samples i32.const 4 i32.mul i32.ge_u br_if $done"
            "    local.get $at"
            "    local.get $at f32.load offset=1024 global.get $gain f32.mul"
            "    f32.store offset=1024"
            "    local.get $at i32.const 4 i32.add local.set $at br $next"
            "  end end)"
            "(func $process (export \"sushidsp_process\") (param $samples i32) " +
            process + ")" + reset + ")");
    }
} // namespace TestSupport
