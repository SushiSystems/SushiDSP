/**************************************************************************/
/* jmc80_low_input.cpp                                                    */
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
 * @file jmc80_low_input.cpp
 * @brief Implements the JMC 80's Low jack up to V1b's grid from the factory schematic.
 * @author Mustafa Garip & Sushi Systems
 */

#include "jmc80_low_input.hpp"

#include <SushiDSP/foundation/circuits/potentiometer_taper.hpp>

#include "jmc80_first_stages.hpp"
#include "jmc80_parameters.hpp"
#include "jmc80_treble_peaker.hpp"

namespace SushiDSP::Jmc80Parts
{
    namespace
    {
        /// @brief Returns the peaker, the 1 MOhm log pot with 1 nF to its wiper, and V1b's grid.
        GainControlComponents network_parts(PartBench& bench)
        {
            const PeakerParts peaker = fitted_peaker(bench);
            const DrawnTriode v1b = fitted(bench, "V1B", K_V1B);
            GainControlComponents parts{};
            parts.source = FirstOrderImpedance::resistor(K_TRIODE_SOURCE_RESISTANCE);
            // No capacitor stands between the jack and the peaker; one farad is a wire here.
            parts.coupling_farads = 1.0;
            parts.series_ohms = peaker.series_ohms;
            parts.series_farads = peaker.series_farads;
            parts.potentiometer_ohms = K_VOLUME_POT_OHMS;
            parts.bright_farads = 1.0e-9;
            parts.grid_farads = grid_capacitance_farads(v1b);
            return parts;
        }
    } // namespace

    LowInput::LowInput(AmplifierBench& bench)
        : network_(bench.sample_rate(), network_parts(bench.parts()))
    {
    }

    std::uint32_t LowInput::switch_positions(const PanelValues&) const
    {
        return 0;
    }

    void LowInput::apply_switches(const PanelValues&)
    {
    }

    void LowInput::apply_knobs(const PanelValues& panel)
    {
        network_.set_position(audio_taper_position(panel[Control::K_PREAMP]));
    }

    void LowInput::process(const float* input, float* output, std::uint32_t samples)
    {
        for (std::uint32_t i = 0; i < samples; ++i)
        {
            output[i] = network_.process_sample(input[i]);
        }
    }

    void LowInput::reset()
    {
        network_.reset();
    }

    void LowInput::take_newton_tally(NewtonRaphsonSolver::Tally&) noexcept
    {
    }
} // namespace SushiDSP::Jmc80Parts
