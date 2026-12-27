/**************************************************************************/
/* jmc80_treble_peaker.hpp                                                */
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
 * @file jmc80_treble_peaker.hpp
 * @brief Holds the two parts ahead of the JMC80's preamp volume.
 * @author Mustafa Garip
 */

#pragma once

#include <SushiDSP/foundation/core/part_group.hpp>

namespace SushiDSP::Jmc80Parts
{
    /// @brief The treble peaker both jacks share, 470 kOhm beside 470 pF, and the pot behind it.
    inline constexpr double K_PEAKER_OHMS = 470000.0, K_PEAKER_FARADS = 470.0e-12;
    inline constexpr double K_VOLUME_POT_OHMS = 1000000.0;

    /// @brief The peaker as it is fitted.
    struct PeakerParts
    {
            double series_ohms;   ///< The resistor.
            double series_farads; ///< The capacitor across it.
    };

    /// @brief Returns the peaker with a person's changes.
    inline PeakerParts fitted_peaker(PartBench& bench)
    {
        const PartGroup fit(bench, "Treble peaker");
        return {fit.resistor("series_resistor", "Series resistor", K_PEAKER_OHMS),
                fit.capacitor("treble_capacitor", "Treble capacitor", K_PEAKER_FARADS)};
    }
} // namespace SushiDSP::Jmc80Parts
