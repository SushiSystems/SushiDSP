/**************************************************************************/
/* jmc90_normal_channel.cpp                                               */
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
 * @file jmc90_normal_channel.cpp
 * @brief Implements the JMC 90's channel A from the factory's preamplifier drawing.
 * @author Mustafa Garip & Sushi Systems
 */

#include "jmc90_normal_channel.hpp"

#include "jmc90_parameters.hpp"

namespace SushiDSP::Jmc90Parts
{
    namespace
    {
        /// @brief IC1a: 100 kOhm and 22 pF over 15 kOhm and 0.1 uF.
        constexpr InputAmplifierComponents K_INPUT{15000.0, 0.1e-6, 22.0e-12};
    } // namespace

    NormalChannel::NormalChannel(AmplifierBench& bench)
        : input_(bench.build<InputAmplifier>("Normal input", K_INPUT)), clipper_(bench),
          tone_(bench)
    {
    }

    std::uint32_t NormalChannel::switch_positions(const PanelValues&) const
    {
        return 0;
    }

    void NormalChannel::apply_switches(const PanelValues&)
    {
    }

    void NormalChannel::apply_knobs(const PanelValues& panel)
    {
        clipper_.set_position(panel[Control::K_PREAMP_VOLUME]);
        tone_.apply_knobs(panel);
    }

    void NormalChannel::process(const float* input, float* output, std::uint32_t samples)
    {
        for (std::uint32_t i = 0; i < samples; ++i)
        {
            output[i] =
                tone_.process_sample(clipper_.process_sample(input_.process_sample(input[i])));
        }
    }

    void NormalChannel::reset()
    {
        input_.reset();
        clipper_.reset();
        tone_.reset();
    }

    void NormalChannel::take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept
    {
        tone_.take_newton_tally(into);
    }
} // namespace SushiDSP::Jmc90Parts
