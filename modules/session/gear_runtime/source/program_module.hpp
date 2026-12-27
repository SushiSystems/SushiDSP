/**************************************************************************/
/* program_module.hpp                                                     */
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
 * @file program_module.hpp
 * @brief Declares a compiled module and what it exports.
 * @author Mustafa Garip
 */

#pragma once

#include <array>
#include <memory>
#include <string>

#include <wasmtime.h>

#include "program_engine.hpp"
#include "program_functions.hpp"
#include "wasmtime_handles.hpp"

namespace SushiDSP
{
    /// @brief A module compiled to machine code, which asks for nothing from outside. Any thread.
    class ProgramModule final
    {
        public:
            /// @brief Compiles a module on the calling thread.
            /// @param reason_out Receives why it was refused.
            /// @return The module, or nullptr.
            [[nodiscard]] static std::shared_ptr<const ProgramModule>
            compile(std::shared_ptr<const ProgramEngine> engine, const std::string& bytes,
                    std::string& reason_out);

            /// @brief Tells whether it exports a function under its name with its signature.
            bool offers(ProgramFunction function) const noexcept;

            /// @brief Tells whether it exports its memory as "memory".
            bool offers_memory() const noexcept;

            /// @brief Returns the engine it was compiled by.
            const ProgramEngine& engine() const noexcept;

            /// @brief Returns Wasmtime's module.
            const wasmtime_module_t& get() const noexcept;

        private:
            /// @brief Takes a compiled module and reads its exports.
            ProgramModule(std::shared_ptr<const ProgramEngine> engine,
                          WasmtimeOwned<wasmtime_module_t> module);

            std::shared_ptr<const ProgramEngine> engine_;
            WasmtimeOwned<wasmtime_module_t> module_;
            std::array<bool, K_PROGRAM_FUNCTIONS.size()> offered_{};
            bool offers_memory_ = false;
    };
} // namespace SushiDSP
