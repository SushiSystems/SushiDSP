/**************************************************************************/
/* triple_krown_loop_return.cpp                                           */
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
 * @file triple_krown_loop_return.cpp
 * @brief Implements the stage behind the Triple Krown's effects loop.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/nodes/triple_krown/README.md
 */

#include "triple_krown_loop_return.hpp"

#include <SushiDSP/foundation/circuits/potentiometer_taper.hpp>

#include "triple_krown_parameters.hpp"
#include "triple_krown_supplies.hpp"

namespace SushiDSP::TripleKrownParts
{
    namespace
    {
        /// @brief V5B: 120 kOhm from C over 1.5 kOhm.
        constexpr BiasedTriodeComponents K_V5B{
            {Supply::K_C, 120000.0, 1500.0, 0.0}, {}, 4000.0, 850000.0};

        /// @brief Returns 47 nF and 100 kOhm into the 1 MOhm OUTPUT pot.
        GainControlComponents output_parts(const BiasedTriodeStage& source)
        {
            GainControlComponents parts{};
            parts.source = source.output_impedance();
            parts.coupling_farads = 0.047e-6;
            parts.series_ohms = 100000.0;
            parts.potentiometer_ohms = 1000000.0;
            parts.grid_leak_ohms = 1000000.0;
            parts.grid_farads = 70.0e-12;
            return parts;
        }
    } // namespace

    LoopReturn::LoopReturn(AmplifierBench& bench)
        : v5b_(bench.build<BiasedTriodeStage>("V5B", K_V5B)),
          output_(bench.build<GainControl>("Behind V5B", output_parts(v5b_)))
    {
    }

    std::uint32_t LoopReturn::switch_positions(const PanelValues&) const
    {
        return 0;
    }

    void LoopReturn::apply_switches(const PanelValues&)
    {
    }

    void LoopReturn::apply_knobs(const PanelValues& panel)
    {
        output_.set_position(audio_taper_position(panel[Control::K_AMP_OUTPUT]));
    }

    void LoopReturn::process(const float* input, float* output, std::uint32_t samples)
    {
        for (std::uint32_t i = 0; i < samples; ++i)
        {
            output[i] = output_.process_sample(v5b_.process_sample(input[i]));
        }
    }

    void LoopReturn::reset()
    {
        v5b_.reset();
        output_.reset();
    }

    void LoopReturn::take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept
    {
        v5b_.take_newton_tally(into);
    }
} // namespace SushiDSP::TripleKrownParts
