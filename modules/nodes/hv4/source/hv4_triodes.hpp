/**************************************************************************/
/* hv4_triodes.hpp                                                        */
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
 * @file hv4_triodes.hpp
 * @brief Declares the HV-4's four measured triodes and what stands at their grids and cathodes.
 * @author Mustafa Garip
 */

#pragma once

#include <SushiDSP/foundation/circuits/amplifier/drawn_triode.hpp>
#include <SushiDSP/foundation/core/part_bench.hpp>

#include "hv4_grid_filter.hpp"

namespace SushiDSP::Hv4Parts
{
    /// @brief V1a's plate as a channel's coupling capacitor sees it.
    struct PlateSource
    {
            double impedance_ohms; ///< The tube beside its plate resistor.
            float open_circuit;    ///< The unloaded gain over the gain V1a runs at.
    };

    /// @brief A triode with the two corners at its grid and its cathode.
    struct GridStage
    {
            DrawnTriode triode;        ///< The tube, its source_ohms the grid stopper.
            GridFilterFigures corners; ///< The cathode capacitor's corners and the gain.
    };

    /// @name Returns one tube with a person's changes, noted under its name: "V1A", "V2A", "V3A"
    /// or "V4A".
    /// @{
    [[nodiscard]] DrawnTriode fitted_v1a(PartBench& bench);
    [[nodiscard]] DrawnTriode fitted_v4a(PartBench& bench);

    /// @param zero_hz The corner of the cathode capacitor against its resistor.
    /// @param pole_hz The same capacitor against the cathode's impedance.
    [[nodiscard]] GridStage fitted_v2a(PartBench& bench, double zero_hz, double pole_hz);

    /// @brief Fits V3a with its 680 ohms and 2.2 uF against 96.0 of mu and 41.55 kOhm of plate
    /// resistance over 120 kOhm: 2.97 dB of loss below the zero.
    [[nodiscard]] GridStage fitted_v3a(PartBench& bench, double zero_hz = 106.4,
                                       double pole_hz = 149.8);
    /// @}

    /// @brief Returns what V1a drives a channel through, with a person's changes.
    [[nodiscard]] PlateSource fitted_v1a_plate(PartBench& bench);
} // namespace SushiDSP::Hv4Parts
