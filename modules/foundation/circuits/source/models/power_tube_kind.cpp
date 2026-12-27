/**************************************************************************/
/* power_tube_kind.cpp                                                    */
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
 * @file power_tube_kind.cpp
 * @brief Holds the figures of the power tubes.
 * @author Mustafa Garip
 */

#include <SushiDSP/foundation/circuits/models/power_tube_kind.hpp>

namespace SushiDSP
{
    namespace
    {
        /// @brief The power tubes in the order of PowerTubeKind.
        /// @see modules/foundation/circuits/README.md, "The power tubes"
        constexpr PowerTubeFigures K_POWER_TUBES[] = {
            {"EL34", -12.2, 250.0, 0.100, 11.0}, {"6L6GC", -14.0, 250.0, 0.072, 8.0},
            {"KT88", -15.0, 250.0, 0.140, 8.0},  {"6550", -14.0, 250.0, 0.140, 8.0},
            {"6V6GT", -12.5, 250.0, 0.045, 9.8},
        };
    } // namespace

    const PowerTubeFigures& power_tube_figures(PowerTubeKind kind)
    {
        return K_POWER_TUBES[static_cast<std::size_t>(kind)];
    }

    const std::vector<std::string>& power_tube_names()
    {
        static const std::vector<std::string> K_NAMES = []
        {
            std::vector<std::string> names;
            for (const PowerTubeFigures& tube : K_POWER_TUBES)
            {
                names.emplace_back(tube.name);
            }
            return names;
        }();
        return K_NAMES;
    }
} // namespace SushiDSP
