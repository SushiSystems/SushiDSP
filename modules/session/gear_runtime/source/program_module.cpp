/**************************************************************************/
/* program_module.cpp                                                     */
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
 * @file program_module.cpp
 * @brief Implements a compiled module and what it exports.
 * @author Mustafa Garip
 */

#include "program_module.hpp"

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <utility>

namespace SushiDSP
{
    namespace
    {
        /// @brief Returns a name of Wasmtime's as a view into it.
        std::string_view view_of(const wasm_name_t& name)
        {
            return {name.data, name.size};
        }

        /// @brief Returns what a module asks for first, as "module.name", or "" when for nothing.
        std::string first_import(const wasmtime_module_t& module)
        {
            wasm_importtype_vec_t imports;
            wasmtime_module_imports(&module, &imports);
            std::string first;
            if (imports.size > 0)
            {
                first += view_of(*wasm_importtype_module(imports.data[0]));
                first += '.';
                first += view_of(*wasm_importtype_name(imports.data[0]));
            }
            wasm_importtype_vec_delete(&imports);
            return first;
        }

        /// @brief Returns the letter ProgramSignature has for a type, or '?'.
        char letter_of(const wasm_valtype_t& type)
        {
            switch (wasm_valtype_kind(&type))
            {
            case WASM_I32:
                return 'i';
            case WASM_F32:
                return 'f';
            case WASM_F64:
                return 'd';
            default:
                return '?';
            }
        }

        /// @brief Returns a letter for each type of a list.
        std::string letters_of(const wasm_valtype_vec_t& types)
        {
            std::string letters;
            for (std::size_t type = 0; type < types.size; ++type)
            {
                letters += letter_of(*types.data[type]);
            }
            return letters;
        }

        /// @brief Tells whether an export is a function of the interface.
        bool is_function(const wasm_exporttype_t& exported, const ProgramSignature& signature)
        {
            const wasm_functype_t* function =
                wasm_externtype_as_functype_const(wasm_exporttype_type(&exported));
            return function != nullptr &&
                   view_of(*wasm_exporttype_name(&exported)) == signature.name &&
                   letters_of(*wasm_functype_params(function)) == signature.parameters &&
                   letters_of(*wasm_functype_results(function)) == signature.results;
        }

        /// @brief Tells whether an export is the memory the host reads.
        bool is_memory(const wasm_exporttype_t& exported)
        {
            return wasm_externtype_kind(wasm_exporttype_type(&exported)) == WASM_EXTERN_MEMORY &&
                   view_of(*wasm_exporttype_name(&exported)) == "memory";
        }
    } // namespace

    std::shared_ptr<const ProgramModule>
    ProgramModule::compile(std::shared_ptr<const ProgramEngine> engine, const std::string& bytes,
                           std::string& reason_out)
    {
        wasmtime_module_t* compiled = nullptr;
        const WasmtimeOwned<wasmtime_error_t> error(
            wasmtime_module_new(&engine->get(), reinterpret_cast<const std::uint8_t*>(bytes.data()),
                                bytes.size(), &compiled));
        WasmtimeOwned<wasmtime_module_t> module(compiled);
        if (error != nullptr)
        {
            reason_out = "it is no WebAssembly module that can run here: " + cause_of(*error) + ".";
            return nullptr;
        }
        const std::string import = first_import(*module);
        if (!import.empty())
        {
            reason_out = "it asks for " + import + ", and a program gets nothing from outside.";
            return nullptr;
        }
        return std::shared_ptr<const ProgramModule>(
            new ProgramModule(std::move(engine), std::move(module)));
    }

    ProgramModule::ProgramModule(std::shared_ptr<const ProgramEngine> engine,
                                 WasmtimeOwned<wasmtime_module_t> module)
        : engine_(std::move(engine)), module_(std::move(module))
    {
        wasm_exporttype_vec_t exports;
        wasmtime_module_exports(module_.get(), &exports);
        for (std::size_t place = 0; place < exports.size; ++place)
        {
            const wasm_exporttype_t& exported = *exports.data[place];
            offers_memory_ = offers_memory_ || is_memory(exported);
            for (std::size_t function = 0; function < offered_.size(); ++function)
            {
                offered_[function] =
                    offered_[function] || is_function(exported, K_PROGRAM_FUNCTIONS[function]);
            }
        }
        wasm_exporttype_vec_delete(&exports);
    }

    bool ProgramModule::offers(ProgramFunction function) const noexcept
    {
        return offered_[static_cast<std::size_t>(function)];
    }

    bool ProgramModule::offers_memory() const noexcept
    {
        return offers_memory_;
    }

    const ProgramEngine& ProgramModule::engine() const noexcept
    {
        return *engine_;
    }

    const wasmtime_module_t& ProgramModule::get() const noexcept
    {
        return *module_;
    }
} // namespace SushiDSP
