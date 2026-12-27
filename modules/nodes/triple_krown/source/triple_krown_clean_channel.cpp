/**************************************************************************/
/* triple_krown_clean_channel.cpp                                         */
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
 * @file triple_krown_clean_channel.cpp
 * @brief Implements channel 1 of the Triple Krown.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/nodes/triple_krown/README.md
 */

#include "triple_krown_clean_channel.hpp"

#include <SushiDSP/foundation/circuits/potentiometer_taper.hpp>

#include "triple_krown_parameters.hpp"
#include "triple_krown_supplies.hpp"

namespace SushiDSP::TripleKrownParts
{
    namespace
    {
        constexpr std::size_t K_CHANNEL = 0;

        /// @brief The 0.47 uF and 15 uF across V1's cathodes.
        constexpr CathodeBypass K_FULL_BYPASS{15.47e-6, 0.0};

        /// @brief V1A: 100 kOhm from E over 1.5 kOhm.
        constexpr BiasedTriodeComponents K_V1A{
            {Supply::K_E, 100000.0, 1500.0, 0.0}, K_FULL_BYPASS, K_GUITAR_SOURCE_OHMS, 78000.0};

        /// @brief V1B: 100 kOhm from E over 1.5 kOhm.
        constexpr BiasedTriodeComponents K_V1B{
            {Supply::K_E, 100000.0, 1500.0, 0.0}, K_FULL_BYPASS, 150000.0, 1000000.0};

        /// @brief V2A: 100 kOhm from C over 1.5 kOhm.
        constexpr BiasedTriodeComponents K_V2A{
            {Supply::K_C, 100000.0, 1500.0, 0.0}, {1.0e-6, 0.0}, 100000.0, 278000.0};

        /// @brief Returns the tone stack, whose bass capacitor is five times the other channels'.
        LoadedToneStackComponents clean_stack_parts(const BiasedTriodeStage& source,
                                                    const BiasedTriodeStage& load)
        {
            LoadedToneStackComponents parts{};
            parts.source = source.output_impedance();
            parts.treble_farads = 250.0e-12;
            parts.slope_ohms = 100000.0;
            parts.bass_farads = 0.1e-6;
            parts.middle_farads = 0.047e-6;
            parts.treble_pot_ohms = 250000.0;
            parts.bass_pot_ohms = 250000.0;
            parts.middle_pot_ohms = 10000.0;
            parts.middle_feed = MiddleFeed::TrackTop;
            parts.volume_pot_ohms = 1000000.0;
            parts.bright_farads = 120.0e-12;
            parts.stopper_ohms = 100000.0;
            parts.grid_farads = load.input_capacitance_farads();
            return parts;
        }

        /// @brief Returns the divider into V2A, which Drive opens above 700 Hz and lifts.
        CoupledDividerComponents v2a_input_parts(bool drive, const BiasedTriodeStage& source,
                                                 const BiasedTriodeStage& load)
        {
            CoupledDividerComponents parts{};
            parts.source = source.output_impedance();
            parts.coupling_farads = drive ? 0.0022e-6 : 0.047e-6;
            parts.series_ohms = drive ? 475000.0 : 2200000.0;
            parts.series_farads = drive ? 500.0e-12 : 20.0e-12;
            parts.shunt_ohms = 415000.0;
            parts.shunt_farads = drive ? 180.0e-12 : 0.0;
            parts.grid_farads = load.input_capacitance_farads();
            return parts;
        }

        /// @brief Returns 47 nF and 150 kOhm into the presence leg and the 1 MOhm master.
        MasterControlComponents master_parts(const BiasedTriodeStage& source)
        {
            MasterControlComponents parts;
            parts.source = source.output_impedance();
            parts.coupling_farads = 0.047e-6;
            parts.series_ohms = 150000.0;
            parts.leg_farads = 3.0e-9;
            parts.leg_ohms = 22000.0;
            parts.leg_pot_ohms = 250000.0;
            parts.pot_ohms = 1000000.0;
            parts.load_ohms = K_SEND_LEAK_OHMS;
            parts.load_farads = K_SEND_FARADS;
            return parts;
        }
    } // namespace

    CleanChannel::CleanChannel(AmplifierBench& bench)
        : v1a_(bench.build<BiasedTriodeStage>("V1A", K_V1A)),
          v1b_(bench.build<BiasedTriodeStage>("V1B", K_V1B)),
          v2a_(bench.build<BiasedTriodeStage>("V2A", K_V2A)),
          tone_stack_(
              bench.build<LoadedToneStack>("Clean tone stack", clean_stack_parts(v1a_, v1b_))),
          v2a_inputs_{bench.build<CoupledDivider>("Into V2A", v2a_input_parts(false, v1b_, v2a_)),
                      bench.build<CoupledDivider>("Into V2A", v2a_input_parts(true, v1b_, v2a_))},
          master_(bench.build<MasterControl>("Clean master", master_parts(v2a_)))
    {
    }

    std::uint32_t CleanChannel::switch_positions(const PanelValues& panel) const
    {
        return panel.is_on(Control::of_channel(K_CHANNEL, ChannelControl::K_TIGHT)) ? 1u : 0u;
    }

    void CleanChannel::apply_switches(const PanelValues& panel)
    {
        drive_ = switch_positions(panel);
    }

    void CleanChannel::apply_knobs(const PanelValues& panel)
    {
        const auto knob = [&panel](std::size_t control)
        {
            return panel[Control::of_channel(K_CHANNEL, control)];
        };
        ToneStackPositions positions{};
        positions.treble = audio_taper_position(knob(ChannelControl::K_TREBLE));
        positions.middle = audio_taper_position(knob(ChannelControl::K_MIDDLE));
        positions.bass = audio_taper_position(knob(ChannelControl::K_BASS));
        positions.volume = audio_taper_position(knob(ChannelControl::K_GAIN));
        tone_stack_.set_positions(positions);
        master_.set_position(audio_taper_position(knob(ChannelControl::K_MASTER)),
                             knob(ChannelControl::K_PRESENCE));
    }

    void CleanChannel::process(const float* input, float* output, std::uint32_t samples)
    {
        CoupledDivider& v2a_input = v2a_inputs_[drive_];
        for (std::uint32_t i = 0; i < samples; ++i)
        {
            const float first = tone_stack_.process_sample(v1a_.process_sample(input[i]));
            const float second = v2a_input.process_sample(v1b_.process_sample(first));
            output[i] = K_SEND_GAIN * master_.process_sample(v2a_.process_sample(second));
        }
    }

    void CleanChannel::reset()
    {
        for (BiasedTriodeStage* stage : {&v1a_, &v1b_, &v2a_})
        {
            stage->reset();
        }
        tone_stack_.reset();
        for (CoupledDivider& divider : v2a_inputs_)
        {
            divider.reset();
        }
        master_.reset();
    }

    void CleanChannel::take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept
    {
        for (BiasedTriodeStage* stage : {&v1a_, &v1b_, &v2a_})
        {
            stage->take_newton_tally(into);
        }
    }
} // namespace SushiDSP::TripleKrownParts
