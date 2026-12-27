/**************************************************************************/
/* wasm_program.hpp                                                       */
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
 * @file wasm_program.hpp
 * @brief Declares a program that is a WebAssembly module.
 * @author Mustafa Garip
 */

#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include <SushiDSP/foundation/core/gear_program.hpp>

#include "program_description.hpp"
#include "program_module.hpp"

namespace SushiDSP
{
    /// @brief A checked module whose copies play.
    class WasmProgram final : public GearProgram
    {
        public:
            /// @param told What a copy of @p module told about itself.
            WasmProgram(std::shared_ptr<const ProgramModule> module, ProgramDescription told);

            const std::vector<ProgramKnob>& knobs() const override;

            std::uint32_t oversampling() const override;

            std::unique_ptr<RunningProgram> start(double sample_rate,
                                                  std::uint32_t max_samples) const override;

        private:
            std::shared_ptr<const ProgramModule> module_;
            ProgramDescription told_;
    };
} // namespace SushiDSP
