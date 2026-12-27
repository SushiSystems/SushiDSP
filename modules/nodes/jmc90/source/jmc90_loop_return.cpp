/**************************************************************************/
/* jmc90_loop_return.cpp                                                  */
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
 * @file jmc90_loop_return.cpp
 * @brief Implements the stages behind the effects loop from the factory's drawings.
 * @author Mustafa Garip & Sushi Systems
 */

#include "jmc90_loop_return.hpp"

#include <cmath>

#include <SushiDSP/foundation/circuits/potentiometer_taper.hpp>

#include "jmc90_parameters.hpp"
#include "jmc90_supplies.hpp"

namespace SushiDSP::Jmc90Parts
{
    namespace
    {
        /// @brief IC5a: the loop's 220 kOhm normal path into 100 kOhm beside 47 pF.
        constexpr InvertingAmplifierComponents K_RETURN{10.0e-6, 220000.0, 100000.0, 47.0e-12};

        /// @brief The 2.2 MOhm into V2b, and the reverb drive's 690 kOhm beside it on V2a.
        constexpr double K_V2B_SERIES_OHMS = 2200000.0, K_REVERB_DRIVE_OHMS = 690000.0;

        /// @brief V2a: 100 kOhm over 2.2 kOhm.
        constexpr BiasedTriodeComponents K_V2A{
            {K_SUPPLY_VOLTS, 100000.0, 2200.0,
             K_V2B_SERIES_OHMS* K_REVERB_DRIVE_OHMS / (K_V2B_SERIES_OHMS + K_REVERB_DRIVE_OHMS)},
            {},
            1000.0};

        /// @brief The corner of 47 nF into V2a's load.
        constexpr double K_V2A_COUPLING_HZ = 6.0;

        /// @brief The presence leg across V2a's cathode: 470 ohms, 0.22 uF and a 10 kOhm pot.
        constexpr double K_PRESENCE_OHMS = 470.0, K_PRESENCE_POT_OHMS = 10000.0;
        constexpr double K_PRESENCE_FARADS = 0.22e-6;

        /// @brief The presence movement below which the leg is left alone.
        constexpr float K_PRESENCE_EPSILON = 1.0e-4f;

        /// @brief V2b: 100 kOhm over 1.2 kOhm, 470 kOhm from its plate, 220 kOhm and the silent
        /// reverb return's 900 kOhm to ground, and both masters' 220 kOhm for a load.
        constexpr PlateFeedbackComponents K_V2B{{K_SUPPLY_VOLTS, 100000.0, 1200.0, 110000.0},
                                                K_V2B_SERIES_OHMS + 38000.0,
                                                176786.0,
                                                470000.0,
                                                false};

        /// @brief IC8: 0.1 uF and 220 kOhm into a 1 MOhm log rheostat beside 22 pF.
        constexpr InvertingAmplifierComponents K_MASTER{0.1e-6, 220000.0, 1000000.0, 22.0e-12};
    } // namespace

    LoopReturn::LoopReturn(AmplifierBench& bench)
        : master_control_(Control::K_MASTER_A),
          return_(bench.build<InvertingAmplifier>("Loop return", K_RETURN)),
          v2a_(bench.build<BiasedTriodeStage>("V2A", K_V2A)),
          v2b_(fitted(bench.parts(), "V2B", K_V2B)),
          master_(bench.build<InvertingAmplifier>("Masters", K_MASTER))
    {
        return_.set_position(1.0);
        v2a_coupling_.set_first_order_high_pass(bench.sample_rate(), K_V2A_COUPLING_HZ);
    }

    std::uint32_t LoopReturn::switch_positions(const PanelValues& panel) const
    {
        return panel.choice(Control::K_CHANNEL);
    }

    void LoopReturn::apply_switches(const PanelValues& panel)
    {
        master_control_ =
            panel.choice(Control::K_CHANNEL) == 0 ? Control::K_MASTER_A : Control::K_MASTER_B;
    }

    void LoopReturn::apply_knobs(const PanelValues& panel)
    {
        const float presence = panel[Control::K_PRESENCE];
        if (std::fabs(presence - applied_presence_) > K_PRESENCE_EPSILON)
        {
            v2a_.set_bypass(
                {K_PRESENCE_FARADS, K_PRESENCE_OHMS + (1.0 - presence) * K_PRESENCE_POT_OHMS});
            applied_presence_ = presence;
        }
        master_.set_position(audio_taper_position(panel[master_control_]));
    }

    void LoopReturn::process(const float* input, float* output, std::uint32_t samples)
    {
        for (std::uint32_t i = 0; i < samples; ++i)
        {
            const float plate = v2a_.process_sample(return_.process_sample(input[i]));
            output[i] =
                master_.process_sample(v2b_.process_sample(v2a_coupling_.process_sample(plate)));
        }
    }

    void LoopReturn::reset()
    {
        return_.reset();
        v2a_.reset();
        v2a_coupling_.reset();
        v2b_.reset();
        master_.reset();
    }

    void LoopReturn::take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept
    {
        v2a_.take_newton_tally(into);
        v2b_.take_newton_tally(into);
    }
} // namespace SushiDSP::Jmc90Parts
