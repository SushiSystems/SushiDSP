/**************************************************************************/
/* hv4_third_channel.cpp                                                  */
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
 * @file hv4_third_channel.cpp
 * @brief Implements the HV-4's third channel from its preamplifier schematic.
 * @author Mustafa Garip & Sushi Systems
 */

#include "hv4_third_channel.hpp"

#include <cmath>

#include <SushiDSP/foundation/core/part_group.hpp>

#include "hv4_parameters.hpp"
#include "hv4_supplies.hpp"

namespace SushiDSP::Hv4Parts
{
    namespace
    {
        // Each "Section" below is one of the HV-4 dossier's; see modules/nodes/hv4/README.md.

        constexpr double K_GAIN_COUPLING_CAPACITOR_FARADS = 1e-9;  // Section 3.1: C13.
        constexpr double K_GAIN_SERIES_RESISTANCE_OHMS = 220000.0; // Section 3.1: R14.
        constexpr double K_GAIN_POTENTIOMETER_OHMS = 250000.0;     // Section 3.2: the GAIN pot.
        constexpr double K_PI = 3.14159265358979323846;

        /// @brief Sections 3.3, 3.4 and 6: the corners of 680 ohms with 1 uF on V2a and 2.2 uF on
        /// V3a, 8.22 dB of loss below each zero.
        constexpr double K_V2A_ZERO_HZ = 234.0, K_V2A_POLE_HZ = 603.0;
        constexpr double K_V3A_ZERO_HZ = 106.0, K_V3A_POLE_HZ = 274.0;
    } // namespace

    ThirdChannel::ThirdChannel(AmplifierBench& bench)
        : ThirdChannel(bench, fitted_v2a(bench.parts(), K_V2A_ZERO_HZ, K_V2A_POLE_HZ),
                       fitted_v3a(bench.parts(), K_V3A_ZERO_HZ, K_V3A_POLE_HZ))
    {
    }

    ThirdChannel::ThirdChannel(AmplifierBench& bench, const GridStage& v2a, const GridStage& v3a)
        : sample_rate_(bench.sample_rate()), lead_stage_(bench, v2a, v2a.triode.source_ohms),
          deck_(bench, "Channel 3", v3a, v3a.triode.source_ohms, MixLeg::LeadUnloaded)
    {
        const PartGroup fit(bench.parts(), "Channel 3 gain");
        coupling_farads_ = fit.capacitor("coupling_capacitor", "Coupling capacitor",
                                         K_GAIN_COUPLING_CAPACITOR_FARADS);
        ahead_ohms_ =
            fitted_v1a_plate(bench.parts()).impedance_ohms +
            fit.resistor("series_resistor", "Series resistor", K_GAIN_SERIES_RESISTANCE_OHMS);
        pot_ohms_ = fit.pot("pot", "Pot", K_GAIN_POTENTIOMETER_OHMS);
    }

    std::uint32_t ThirdChannel::switch_positions(const PanelValues&) const
    {
        return 0;
    }

    void ThirdChannel::apply_switches(const PanelValues&)
    {
    }

    void ThirdChannel::apply_knobs(const PanelValues& panel)
    {
        const float gain = panel[Control::K_CH3_GAIN];
        const double below = gain * pot_ohms_;
        const double total = ahead_ohms_ + below;
        if (std::fabs(gain - applied_gain_) > K_COEFFICIENT_EPSILON)
        {
            const double corner_hz = 1.0 / (2.0 * K_PI * coupling_farads_ * total);
            gain_high_pass_.set_first_order_high_pass(sample_rate_, corner_hz);
            applied_gain_ = gain;
        }
        gain_pot_ = static_cast<float>(below / total);
        deck_.set_positions({panel[Control::K_CH3_BASS], panel[Control::K_CH3_MIDDLE],
                             panel[Control::K_CH3_TREBLE], panel[Control::K_CH3_VOLUME]});
    }

    void ThirdChannel::process(const float* input, float* output, std::uint32_t samples)
    {
        for (std::uint32_t i = 0; i < samples; ++i)
        {
            const float gained = gain_high_pass_.process_sample(input[i]) * gain_pot_;
            output[i] = deck_.process_sample(lead_stage_.process_sample(gained));
        }
    }

    void ThirdChannel::reset()
    {
        gain_high_pass_.reset();
        lead_stage_.reset();
        deck_.reset();
    }

    void ThirdChannel::take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept
    {
        lead_stage_.take_newton_tally(into);
        deck_.take_newton_tally(into);
    }
} // namespace SushiDSP::Hv4Parts
