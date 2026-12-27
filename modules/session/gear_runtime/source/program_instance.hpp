/**************************************************************************/
/* program_instance.hpp                                                   */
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
 * @file program_instance.hpp
 * @brief Declares one running copy of a module, with a memory of its own.
 * @author Mustafa Garip
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>

#include <wasmtime.h>

#include "program_functions.hpp"
#include "program_module.hpp"
#include "wasmtime_handles.hpp"

namespace SushiDSP
{
    /// @brief Holds a call's arguments, and its result in the first place afterwards.
    using ProgramValues = std::array<wasmtime_val_raw_t, 2>;

    /// @brief Holds how many epochs a program gets to prepare itself: two seconds.
    inline constexpr std::uint64_t K_PREPARING_EPOCHS = 40;

    /// @brief Holds how many epochs a program gets for one call while it plays: a fifth of a
    /// second.
    inline constexpr std::uint64_t K_PLAYING_EPOCHS = 4;

    /// @brief One copy of a module. One thread at a time.
    class ProgramInstance final
    {
        public:
            /// @brief Starts a copy within the limits every program has.
            /// @param reason_out Receives why it could not be started.
            /// @return The copy, or nullptr.
            [[nodiscard]] static std::unique_ptr<ProgramInstance>
            start(std::shared_ptr<const ProgramModule> module, std::string& reason_out);

            /// @brief Starts the time anew that the calls from here on may take together.
            void allow(std::uint64_t epochs) noexcept;

            /// @brief Calls a function. Allocates nothing, unless the program breaks off.
            /// @return False when the program broke off, in this call or an earlier one, or does
            /// not offer the function.
            [[nodiscard]] bool call(ProgramFunction function, ProgramValues& values) noexcept;

            /// @brief Returns a place in the program's memory, or nullptr when the bytes there are
            /// not all the program's. Holds until the memory grows.
            /// @pre The module offers its memory.
            std::uint8_t* memory_at(std::uint32_t address, std::size_t bytes) noexcept;

            /// @brief Refuses every later wish for more memory, so rendering asks the system for
            /// none.
            void forbid_growth() noexcept;

            /// @brief Returns why the program broke off, or "" while it runs.
            std::string failure() const;

            /// @brief Returns the module this is a copy of.
            const ProgramModule& module() const noexcept;

        private:
            /// @brief Opens an empty store for a module.
            explicit ProgramInstance(std::shared_ptr<const ProgramModule> module);

            /// @brief Puts the module into the store and finds what it exports.
            void instantiate();

            /// @brief Tells whether the program broke off.
            bool broke_off() const noexcept;

            std::shared_ptr<const ProgramModule> module_;
            WasmtimeOwned<wasmtime_store_t> store_;
            wasmtime_context_t* context_;
            wasmtime_memory_t memory_{};
            std::array<wasmtime_func_t, K_PROGRAM_FUNCTIONS.size()> functions_{};

            // Kept until the copy ends, since giving them back frees memory.
            WasmtimeOwned<wasmtime_error_t> error_;
            WasmtimeOwned<wasm_trap_t> trap_;
    };
} // namespace SushiDSP
