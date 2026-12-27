/**************************************************************************/
/* triode_kind.cpp                                                        */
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
 * @file triode_kind.cpp
 * @brief Holds the figures of the preamplifier's triodes.
 * @author Mustafa Garip
 */

#include <SushiDSP/foundation/circuits/models/triode_kind.hpp>

#include <iterator>

#include <SushiDSP/foundation/circuits/models/triode12_ax7.hpp>

namespace SushiDSP
{
    namespace
    {
        /// @brief The triodes in the order of TriodeKind. The 12AX7 and the 12AU7 have Koren's own
        /// figures; the others are fitted to their data sheets' typical operation.
        /// @see modules/foundation/circuits/README.md, "The triodes"
        constexpr TriodeFigures K_TRIODES[] = {
            {"12AX7", K_TRIODE12_AX7_FIGURES, 1.6, 1.7},
            {"5751", {70.0, 1.1, 1406.4, 500.0, 3000.0}, 1.4, 1.4},
            {"12AT7", {66.0, 1.1, 382.13, 300.0, 3000.0}, 2.2, 1.5},
            {"12AY7", {40.0, 1.4, 2197.3, 600.0, 3000.0}, 1.3, 1.3},
            {"12AU7", {21.5, 1.3, 1180.0, 84.0, 300.0}, 1.6, 1.5},
        };
    } // namespace

    const TriodeFigures& triode_figures(TriodeKind kind)
    {
        return K_TRIODES[static_cast<std::size_t>(kind)];
    }

    const std::vector<std::string>& triode_names()
    {
        static const std::vector<std::string> K_NAMES = []
        {
            std::vector<std::string> names;
            for (const TriodeFigures& triode : K_TRIODES)
            {
                names.emplace_back(triode.name);
            }
            return names;
        }();
        return K_NAMES;
    }
} // namespace SushiDSP
