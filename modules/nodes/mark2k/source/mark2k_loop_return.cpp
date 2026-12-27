/**************************************************************************/
/* mark2k_loop_return.cpp                                                 */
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
 * @file mark2k_loop_return.cpp
 * @brief Implements the stages behind the Mark IIK's effects loop from its factory schematic.
 * @author Mustafa Garip & Sushi Systems
 */

#include "mark2k_loop_return.hpp"

#include <algorithm>

#include <SushiDSP/foundation/core/calibration.hpp>

#include "mark2k_parameters.hpp"
#include "mark2k_supplies.hpp"

namespace SushiDSP::Mark2kParts
{
    namespace
    {
        /// @brief V2B's cathode with Pull Deep pushed in and pulled.
        constexpr CathodeBypass K_V2B_BYPASS{0.47e-6, 0.0}, K_V2B_DEEP_BYPASS{15.47e-6, 0.0};

        /// @brief V2B: 120 kOhm from C over 1 kOhm.
        constexpr BiasedTriodeComponents K_V2B{
            {Supply::K_C, 120000.0, 1000.0, 0.0}, K_V2B_BYPASS, 4300.0, 14000.0};

        /// @brief Where 0 dB stands on Master 1's track: an audio pot at noon.
        constexpr double K_MASTER_REST = 0.15;

        /// @brief The five traps and the 3.3 kOhm resistors both buses hang from.
        constexpr SliderBusEqualizer::Components K_EQUALIZER{{{{470.0, 3.3e-6, 1.0},
                                                               {470.0, 0.47e-6, 0.39},
                                                               {470.0, 0.22e-6, 0.22},
                                                               {1000.0, 0.15e-6, 0.068},
                                                               {1000.0, 0.033e-6, 0.033}}},
                                                             50000.0,
                                                             3300.0,
                                                             3300.0};

        /// @brief How far the equalizer's output moves from its -27.8 V rest to either rail.
        constexpr float K_LOWEST_VOLTS = -14.4f, K_HIGHEST_VOLTS = 27.8f;

        /// @brief Returns V2B's bypass for one position of Pull Deep.
        constexpr const CathodeBypass& v2b_bypass(bool deep)
        {
            return deep ? K_V2B_DEEP_BYPASS : K_V2B_BYPASS;
        }

        /// @brief Returns Master 1 between V2B's plate and the equalizer's 1 MOhm and 470 kOhm.
        MasterControlComponents master_parts(bool deep, const BiasedTriodeStage& source)
        {
            MasterControlComponents parts;
            parts.wiring = MasterWiring::Rheostat;
            parts.source = source.output_impedance(v2b_bypass(deep));
            parts.coupling_farads = 0.047e-6;
            parts.pot_ohms = 100000.0;
            parts.load_ohms = 320000.0;
            parts.load_farads = 10.0e-12;
            return parts;
        }

        /// @brief Reports whether the equalizer's traps reach ground.
        bool equalizer_is_in(const PanelValues& panel)
        {
            const auto position = static_cast<EqualizerSwitch>(panel.choice(Control::K_EQUALIZER));
            const auto channel = static_cast<Channel>(panel.choice(Control::K_CHANNEL));
            return position == EqualizerSwitch::In ||
                   (position == EqualizerSwitch::Auto && channel == Channel::Lead);
        }
    } // namespace

    LoopReturn::LoopReturn(AmplifierBench& bench)
        : v2b_(bench.build<BiasedTriodeStage>("V2B", K_V2B)),
          masters_{bench.build<MasterControl>("Master", master_parts(false, v2b_)),
                   bench.build<MasterControl>("Master", master_parts(true, v2b_))},
          equalizer_(bench.build<SliderBusEqualizer>("Equalizer", K_EQUALIZER))
    {
    }

    std::uint32_t LoopReturn::switch_positions(const PanelValues& panel) const
    {
        return (panel.is_on(Control::K_DEEP) ? 1u : 0u) | (equalizer_is_in(panel) ? 2u : 0u);
    }

    void LoopReturn::apply_switches(const PanelValues& panel)
    {
        deep_ = panel.is_on(Control::K_DEEP) ? 1 : 0;
        v2b_.set_bypass(v2b_bypass(deep_ != 0));
    }

    void LoopReturn::apply_knobs(const PanelValues& panel)
    {
        const double gain = decibels_to_gain(panel[Control::K_MASTER_1]);
        masters_[deep_].set_position(std::min(1.0, K_MASTER_REST * gain));

        const bool engaged = equalizer_is_in(panel);
        for (std::size_t band = 0; band < Control::K_BAND_COUNT; ++band)
        {
            equalizer_.set_band(band, engaged ? panel[Control::K_FIRST_BAND + band] : 0.0);
        }
    }

    void LoopReturn::process(const float* input, float* output, std::uint32_t samples)
    {
        MasterControl& master = masters_[deep_];
        for (std::uint32_t i = 0; i < samples; ++i)
        {
            const float mastered = master.process_sample(v2b_.process_sample(input[i]));
            output[i] =
                std::clamp(equalizer_.process_sample(mastered), K_LOWEST_VOLTS, K_HIGHEST_VOLTS);
        }
    }

    void LoopReturn::reset()
    {
        v2b_.reset();
        for (MasterControl& master : masters_)
        {
            master.reset();
        }
        equalizer_.reset();
    }

    void LoopReturn::take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept
    {
        v2b_.take_newton_tally(into);
    }
} // namespace SushiDSP::Mark2kParts
