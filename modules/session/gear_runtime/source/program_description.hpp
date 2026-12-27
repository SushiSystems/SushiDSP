/**************************************************************************/
/* program_description.hpp                                                */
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
 * @file program_description.hpp
 * @brief Declares what a program tells about itself, and what of it is refused.
 * @author Mustafa Garip
 */

#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <SushiDSP/foundation/core/gear_program.hpp>

#include "program_instance.hpp"

namespace SushiDSP
{
    /// @brief Holds what a program tells about itself.
    struct ProgramDescription
    {
            std::vector<ProgramKnob> knobs; ///< Lists its knobs.
            std::uint32_t oversampling = 1; ///< Holds the rate it wants: 1, 4 or 8.
    };

    /// @brief Asks a program about itself and checks every answer.
    /// @param reason_out Receives which answer is not one the interface allows.
    [[nodiscard]] std::optional<ProgramDescription> describe_program(ProgramInstance& program,
                                                                     std::string& reason_out);
} // namespace SushiDSP
