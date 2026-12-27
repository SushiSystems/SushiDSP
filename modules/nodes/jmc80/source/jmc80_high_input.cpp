/**************************************************************************/
/* jmc80_high_input.cpp                                                   */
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
 * @file jmc80_high_input.cpp
 * @brief Implements the JMC 80's High jack up to V1b's grid.
 * @author Mustafa Garip & Sushi Systems
 */

#include "jmc80_high_input.hpp"

#include <cmath>

#include <SushiDSP/foundation/circuits/audio_taper_pot.hpp>

#include "jmc80_first_stages.hpp"
#include "jmc80_parameters.hpp"
#include "jmc80_treble_peaker.hpp"

namespace SushiDSP::Jmc80Parts
{
    namespace
    {
        /// @brief V1a: 100 kOhm over a bypassed 2.7 kOhm carrying 0.855584 mA; gm 1.5025 mA/V, ra
        /// 58.465 kOhm, mu 87.8412, the plate at 274.441625 V and 120.747068 V at Vgk = 0
        /// (jmc_v1a).
        constexpr DrawnTriode K_V1A{{K_SUPPLY_VOLTS, K_PLATE_LOAD_OHMS, 2700.0, 0.0},
                                    0.0,
                                    true,
                                    K_TRIODE_SOURCE_RESISTANCE,
                                    K_TRIODE_GRID_LEAK,
                                    -2.310076f,
                                    55.432497f,
                                    PlateSwing{85.558375f, 153.694557f}};

        /// @brief The ceiling of the preamp pot's attenuation, reached with the knob full up.
        constexpr float K_PREAMP_POT_MAX_ATTENUATION = 1.0f / 16.0f;

        /// @brief The mid-band loss of the JMC 80's V1b input network: the 470 kOhm treble-peaker
        /// resistor against V1b's 1 MOhm grid leak, 1e6/(470e3 + 1e6) (jmc_v1b_cold).
        constexpr float K_TREBLE_PEAKER_DIVIDER = 0.680272f;

        /// @brief The corner of the treble peaker's shelf, the geometric mean of the network's
        /// zero at 1/(2*pi*470k*470p) = 720.484 Hz and its pole at 1.47 times that, 1059.112 Hz.
        constexpr float K_TREBLE_PEAKER_HZ = 873.541f;

        /// @brief The peaker's shelf height, which returns the divider above to unity over the
        /// top end: -20*log10(0.680272).
        constexpr float K_TREBLE_PEAKER_SHELF_DB = 3.34635f;

        constexpr float K_COUPLING_CAP_HZ = 120.0f;
        constexpr double K_FILTER_Q = 0.707;
    } // namespace

    HighInput::HighInput(AmplifierBench& bench)
        : v1a_(make_triode_stage(fitted(bench.parts(), "V1A", K_V1A)))
    {
        const PeakerParts peaker = fitted_peaker(bench.parts());
        const double series = peaker.series_ohms / K_PEAKER_OHMS;
        const double divider =
            (K_PEAKER_OHMS + K_VOLUME_POT_OHMS) / (peaker.series_ohms + K_VOLUME_POT_OHMS);
        peaker_divider_ = K_TREBLE_PEAKER_DIVIDER * static_cast<float>(divider);
        treble_peaker_.set_high_shelf(
            bench.sample_rate(),
            K_TREBLE_PEAKER_HZ / (series * peaker.series_farads / K_PEAKER_FARADS),
            K_TREBLE_PEAKER_SHELF_DB - 20.0 * std::log10(divider), K_FILTER_Q);
        coupling_cap_.set_first_order_high_pass(bench.sample_rate(), K_COUPLING_CAP_HZ);
        grid_miller_.set_one_pole_low_pass(bench.sample_rate(),
                                           miller_corner_hz(fitted(bench.parts(), "V1B", K_V1B)));
    }

    std::uint32_t HighInput::switch_positions(const PanelValues&) const
    {
        return 0;
    }

    void HighInput::apply_switches(const PanelValues&)
    {
    }

    void HighInput::apply_knobs(const PanelValues& panel)
    {
        // The knob is an attenuator on a 1.5 audio taper; see modules/nodes/jmc80/README.md.
        preamp_gain_ = audio_taper_pot(panel[Control::K_PREAMP]) * K_PREAMP_POT_MAX_ATTENUATION;
    }

    void HighInput::process(const float* input, float* output, std::uint32_t samples)
    {
        for (std::uint32_t i = 0; i < samples; ++i)
        {
            const float plate = coupling_cap_.process_sample(v1a_.process_sample(input[i]));
            output[i] = grid_miller_.process_sample(
                treble_peaker_.process_sample(plate * preamp_gain_ * peaker_divider_));
        }
    }

    void HighInput::reset()
    {
        v1a_.reset();
        coupling_cap_.reset();
        treble_peaker_.reset();
        grid_miller_.reset();
    }

    void HighInput::take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept
    {
        v1a_.take_newton_tally(into);
    }
} // namespace SushiDSP::Jmc80Parts
