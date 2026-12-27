/**************************************************************************/
/* tube_dreamer_parts.cpp                                                 */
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
 * @file tube_dreamer_parts.cpp
 * @brief Fits the parts of the Tube Dreamer's two circuits.
 * @author Mustafa Garip
 */

#include "tube_dreamer_parts.hpp"

#include <SushiDSP/foundation/circuits/models/diode_kind.hpp>
#include <SushiDSP/foundation/core/part_group.hpp>

namespace SushiDSP::TubeDreamerParts
{
    using tube_dreamer_circuits::ClipComponents;
    using tube_dreamer_circuits::DiodePairPort;
    using tube_dreamer_circuits::ToneComponents;

    ClipComponents fitted(PartBench& bench, ClipComponents drawn)
    {
        const PartGroup fit(bench, "Clipping");
        drawn.input_farads =
            fit.capacitor("input_capacitor", "Input capacitor", drawn.input_farads);
        drawn.input_leak_ohms =
            fit.resistor("input_leak", "Input resistor to ground", drawn.input_leak_ohms);
        drawn.ground_leg_ohms =
            fit.resistor("gain_resistor", "Gain resistor", drawn.ground_leg_ohms);
        drawn.ground_leg_farads =
            fit.capacitor("gain_capacitor", "Gain capacitor", drawn.ground_leg_farads);
        drawn.feedback_fixed_ohms =
            fit.resistor("feedback_resistor", "Feedback resistor", drawn.feedback_fixed_ohms);
        drawn.drive_pot_ohms = fit.pot("drive_pot", "Drive pot", drawn.drive_pot_ohms);
        drawn.feedback_farads =
            fit.capacitor("feedback_capacitor", "Feedback capacitor", drawn.feedback_farads);
        return drawn;
    }

    DiodePairPort fitted_diodes(PartBench& bench)
    {
        const PartGroup fit(bench, "Clipping");
        return {
            diode_of(fit.choice("first_diode", "First diode", diode_names(), DiodeKind::Type1N914)),
            diode_of(
                fit.choice("second_diode", "Second diode", diode_names(), DiodeKind::Type1N914))};
    }

    ToneComponents fitted(PartBench& bench, ToneComponents drawn)
    {
        const PartGroup fit(bench, "Tone");
        drawn.input_series_ohms =
            fit.resistor("input_resistor", "Input resistor", drawn.input_series_ohms);
        drawn.input_shunt_farads =
            fit.capacitor("filter_capacitor", "Filter capacitor", drawn.input_shunt_farads);
        drawn.bias_return_ohms =
            fit.resistor("bias_resistor", "Bias resistor", drawn.bias_return_ohms);
        drawn.tone_pot_ohms = fit.pot("tone_pot", "Tone pot", drawn.tone_pot_ohms);
        drawn.tone_leg_farads =
            fit.capacitor("tone_capacitor", "Tone capacitor", drawn.tone_leg_farads);
        drawn.tone_leg_ohms = fit.resistor("tone_resistor", "Tone resistor", drawn.tone_leg_ohms);
        drawn.feedback_ohms =
            fit.resistor("feedback_resistor", "Feedback resistor", drawn.feedback_ohms);
        drawn.output_farads =
            fit.capacitor("output_capacitor", "Output capacitor", drawn.output_farads);
        drawn.output_series_ohms =
            fit.resistor("output_resistor", "Output resistor", drawn.output_series_ohms);
        drawn.level_pot_ohms = fit.pot("level_pot", "Level pot", drawn.level_pot_ohms);
        return drawn;
    }
} // namespace SushiDSP::TubeDreamerParts
