/**************************************************************************/
/* drawn_triode.hpp                                                       */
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
 * @file drawn_triode.hpp
 * @brief Declares a triode stage by its measured figures and the circuit behind them.
 * @author Mustafa Garip
 */

#pragma once

#include <string>

#include <SushiDSP/foundation/circuits/stages/phase_inverter_presets.hpp>
#include <SushiDSP/foundation/circuits/stages/plate_swing.hpp>
#include <SushiDSP/foundation/circuits/stages/triode_operating_point.hpp>
#include <SushiDSP/foundation/circuits/stages/triode_stage.hpp>
#include <SushiDSP/foundation/core/part_bench.hpp>

namespace SushiDSP
{
    /// @brief A triode stage whose figures were measured, with the circuit they were measured in.
    struct DrawnTriode
    {
            TriodeCircuit circuit;    ///< The tube, its supply and its resistors.
            double tail_ohms;         ///< What the idle current passes and the signal does not.
            bool cathode_bypassed;    ///< Whether a capacitor holds the cathode still.
            float source_ohms;        ///< What drives the grid when it conducts.
            float grid_leak_ohms;     ///< The grid leak.
            float cathode_bias_volts; ///< The measured Vgk at rest.
            float gain;               ///< The measured gain from the grid to the plate.
            PlateSwing plate_swing;   ///< The measured headrooms.
    };

    /// @brief Returns a stage with a person's changes: the figures move by the ratio the Koren law
    /// gives between the two circuits, so an unchanged stage keeps the measured ones.
    [[nodiscard]] DrawnTriode fitted(PartBench& bench, const std::string& group, DrawnTriode drawn);

    /// @brief Builds the stage.
    [[nodiscard]] TriodeStage make_triode_stage(const DrawnTriode& drawn);

    /// @brief Returns what a stage's plate drives its load through: the tube beside its resistor.
    [[nodiscard]] double plate_impedance_ohms(const DrawnTriode& drawn);

    /// @brief Returns the capacitance a stage puts across what drives its grid, in farads.
    [[nodiscard]] double grid_capacitance_farads(const DrawnTriode& drawn);

    /// @brief Returns how far a bare cathode lowers a stage's gain, 1 + Rk (mu + 1) / (ra + Ra).
    [[nodiscard]] double cathode_degeneration(const DrawnTriode& drawn);

    /// @brief A phase inverter modelled as one triode, with what the shared cathode takes back.
    struct DrawnInverter
    {
            DrawnTriode triode;       ///< One half of the pair.
            float input_degeneration; ///< What the input is divided by.
    };

    /// @brief Returns the 82 kOhm pair of phase_inverter_presets.hpp behind one source.
    [[nodiscard]] DrawnInverter drawn_inverter(const SingleTriodeInverter& figures,
                                               float source_ohms, float grid_leak_ohms);

    /// @brief Returns the pair with a person's changes, noted under "Phase inverter".
    [[nodiscard]] DrawnInverter fitted(PartBench& bench, DrawnInverter drawn);
} // namespace SushiDSP
