/**************************************************************************/
/* jmc80_output_stages.cpp                                                */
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
 * @file jmc80_output_stages.cpp
 * @brief Implements the JMC 80's V1b, tone stack and V2a.
 * @author Mustafa Garip & Sushi Systems
 */

#include "jmc80_output_stages.hpp"

#include <SushiDSP/foundation/circuits/amplifier/drawn_triode.hpp>

#include "jmc80_first_stages.hpp"
#include "jmc80_parameters.hpp"

namespace SushiDSP::Jmc80Parts
{
    namespace
    {
        /// @brief V2a: 100 kOhm over a bypassed 820 Ohm carrying 1.519346 mA; gm 2.2682 mA/V, ra
        /// 41.923 kOhm, mu 95.0908, the plate at 208.065440 V and 119.960758 V at Vgk = 0
        /// (jmc_cf's V2a half).
        constexpr DrawnTriode K_V2A{{K_SUPPLY_VOLTS, K_PLATE_LOAD_OHMS, 820.0, 0.0},
                                    0.0,
                                    true,
                                    K_TRIODE_SOURCE_RESISTANCE,
                                    K_TRIODE_GRID_LEAK,
                                    -1.245863f,
                                    67.001549f,
                                    PlateSwing{151.934560f, 88.104683f}};

        /// @brief The flat insertion loss of the passive JMC 80 tone stack, measured on
        /// FmvToneStack(K_JMC80_TONE_STACK) at bass = middle = treble = 0.5 and 1 kHz: 0.4030488,
        /// -7.8928 dB, against the -7.84 dB jmc_fmv's own sweep reads (docs/reference/spice/
        /// jmc_fmv). JmcToneStack is unity at flat and does not carry it.
        constexpr float K_TONE_STACK_INSERTION_LOSS = 0.4030488f;
    } // namespace

    OutputStages::OutputStages(AmplifierBench& bench)
        : v1b_(make_triode_stage(K_V1B)), tone_stack_(bench.sample_rate()),
          v2a_(make_triode_stage(K_V2A))
    {
        const DrawnTriode v2a = fitted(bench.parts(), "V2A", K_V2A);
        v2a_grid_miller_.set_one_pole_low_pass(bench.sample_rate(), miller_corner_hz(v2a));
        v2a_ = make_triode_stage(v2a);
        v1b_ = make_triode_stage(fitted(bench.parts(), "V1B", K_V1B));
    }

    void OutputStages::apply_knobs(const PanelValues& panel)
    {
        if (bass_knob_.take(panel[Control::K_BASS]))
        {
            tone_stack_.set_bass(panel[Control::K_BASS]);
        }
        if (middle_knob_.take(panel[Control::K_MIDDLE]))
        {
            tone_stack_.set_middle(panel[Control::K_MIDDLE]);
        }
        if (treble_knob_.take(panel[Control::K_TREBLE]))
        {
            tone_stack_.set_treble(panel[Control::K_TREBLE]);
        }
    }

    void OutputStages::process(float* samples, std::uint32_t count)
    {
        for (std::uint32_t i = 0; i < count; ++i)
        {
            const float toned = tone_stack_.process_sample(v1b_.process_sample(samples[i])) *
                                K_TONE_STACK_INSERTION_LOSS;
            samples[i] = v2a_.process_sample(v2a_grid_miller_.process_sample(toned));
        }
    }

    void OutputStages::reset()
    {
        v1b_.reset();
        tone_stack_.reset();
        v2a_grid_miller_.reset();
        v2a_.reset();
    }
} // namespace SushiDSP::Jmc80Parts
