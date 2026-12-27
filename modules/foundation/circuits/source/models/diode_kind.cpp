/**************************************************************************/
/* diode_kind.cpp                                                         */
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
 * @file diode_kind.cpp
 * @brief Holds the figures of the clipping diodes.
 * @author Mustafa Garip
 */

#include <SushiDSP/foundation/circuits/models/diode_kind.hpp>

#include <cstddef>

namespace SushiDSP
{
    namespace
    {
        /// @brief What sets one kind of diode apart.
        struct DiodeFigures
        {
                const char* name;       ///< The type's name.
                double saturation_amps; ///< The reverse saturation current.
                double ideality;        ///< The Shockley ideality factor.
        };

        /// @brief The diodes in the order of DiodeKind.
        constexpr DiodeFigures K_DIODES[] = {
            {"1N914", 2.52e-9, 1.752},
            {"1N4007", 7.02767e-9, 1.80803},
            {"1N34A germanium", 2.0e-7, 1.3},
            {"Red LED", 9.3e-19, 1.9},
        };
    } // namespace

    SiliconDiode diode_of(DiodeKind kind)
    {
        const DiodeFigures& figures = K_DIODES[static_cast<std::size_t>(kind)];
        return SiliconDiode(figures.saturation_amps, figures.ideality);
    }

    const std::vector<std::string>& diode_names()
    {
        static const std::vector<std::string> K_NAMES = []
        {
            std::vector<std::string> names;
            for (const DiodeFigures& diode : K_DIODES)
            {
                names.emplace_back(diode.name);
            }
            return names;
        }();
        return K_NAMES;
    }
} // namespace SushiDSP
