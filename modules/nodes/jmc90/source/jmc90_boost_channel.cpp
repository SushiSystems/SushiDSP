/**************************************************************************/
/* jmc90_boost_channel.cpp                                                */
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
 * @file jmc90_boost_channel.cpp
 * @brief Implements the JMC 90's channel B from the factory's preamplifier drawing.
 * @author Mustafa Garip & Sushi Systems
 */

#include "jmc90_boost_channel.hpp"

#include <SushiDSP/foundation/circuits/potentiometer_taper.hpp>

#include "jmc90_parameters.hpp"

namespace SushiDSP::Jmc90Parts
{
    namespace
    {
        /// @brief IC1b: 100 kOhm and 470 pF over 4.7 kOhm and 47 nF.
        constexpr InputAmplifierComponents K_INPUT{4700.0, 0.047e-6, 470.0e-12};

        /// @brief IC6b: 0.22 uF and 10 kOhm into a 1 MOhm log rheostat beside 220 pF.
        constexpr InvertingAmplifierComponents K_GAIN{0.22e-6, 10000.0, 1000000.0, 220.0e-12};
    } // namespace

    BoostChannel::BoostChannel(AmplifierBench& bench)
        : input_(bench.build<InputAmplifier>("Boost input", K_INPUT)),
          gain_(bench.build<InvertingAmplifier>("Boost gain", K_GAIN)), clipper_(bench),
          tone_(bench)
    {
    }

    std::uint32_t BoostChannel::switch_positions(const PanelValues&) const
    {
        return 0;
    }

    void BoostChannel::apply_switches(const PanelValues&)
    {
    }

    void BoostChannel::apply_knobs(const PanelValues& panel)
    {
        gain_.set_position(audio_taper_position(panel[Control::K_GAIN]));
        tone_.apply_knobs(panel);
    }

    void BoostChannel::process(const float* input, float* output, std::uint32_t samples)
    {
        for (std::uint32_t i = 0; i < samples; ++i)
        {
            const float driven = gain_.process_sample(input_.process_sample(input[i]));
            output[i] = tone_.process_sample(clipper_.process_sample(driven));
        }
    }

    void BoostChannel::reset()
    {
        input_.reset();
        gain_.reset();
        clipper_.reset();
        tone_.reset();
    }

    void BoostChannel::take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept
    {
        tone_.take_newton_tally(into);
    }
} // namespace SushiDSP::Jmc90Parts
