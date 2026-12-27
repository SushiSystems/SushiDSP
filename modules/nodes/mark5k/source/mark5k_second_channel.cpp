/**************************************************************************/
/* mark5k_second_channel.cpp                                              */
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
 * @file mark5k_second_channel.cpp
 * @brief Implements channel 2 of the Mark VK from its factory schematic.
 * @author Mustafa Garip & Sushi Systems
 */

#include "mark5k_second_channel.hpp"

#include "mark5k_supplies.hpp"

namespace SushiDSP::Mark5kParts
{
    namespace
    {
        constexpr std::size_t K_CHANNEL = 1;

        /// @brief Returns V1A, over 147 kOhm in Edge and 3 kOhm at the cathode in Crunch.
        BiasedTriodeComponents v1a_parts(SecondMode mode)
        {
            const double plate = mode == SecondMode::Edge ? 147000.0 : 100000.0;
            const double cathode = mode == SecondMode::Crunch ? 3000.0 : 1500.0;
            return {
                {Supply::K_E2, plate, cathode, 0.0}, K_FULL_BYPASS, K_GUITAR_SOURCE_OHMS, 525000.0};
        }

        /// @brief Returns V2A with the cathode network each mode's relays leave it.
        BiasedTriodeComponents v2a_parts(SecondMode mode)
        {
            CathodeBypass bypass{0.22e-6, 1500.0};
            if (mode == SecondMode::Edge)
            {
                bypass = {0.22e-6, 0.0};
            }
            else if (mode == SecondMode::MarkOne)
            {
                bypass = {15.0e-6, 0.0};
            }
            return {{Supply::K_E2, 100000.0, 1500.0, 0.0}, bypass, 120000.0, 73000.0};
        }

        /// @brief Returns the gain pot's network, bright in Edge.
        GainControlComponents gain_parts(SecondMode mode, const BiasedTriodeStage& source,
                                         const BiasedTriodeStage& load)
        {
            GainControlComponents parts{};
            parts.source = source.output_impedance();
            parts.coupling_farads = 5.0e-9;
            parts.coupled_shunt_ohms = 1000000.0;
            parts.series_ohms = 220000.0;
            parts.series_farads = mode == SecondMode::Edge ? 500.0e-12 : 0.0;
            parts.potentiometer_ohms = 1000000.0;
            parts.grid_leak_ohms = 220000.0;
            parts.grid_farads = load.input_capacitance_farads();
            return parts;
        }

        /// @brief Returns the tone stack and the 120, 33, 330 and 470 kOhm ladder behind it.
        ToneNetworkComponents tone_parts(SecondMode mode, const BiasedTriodeStage& source,
                                         const BiasedTriodeStage& load)
        {
            const bool edge = mode == SecondMode::Edge;
            const bool mark_one = mode == SecondMode::MarkOne;
            ToneNetworkComponents parts;
            parts.source = source.output_impedance();
            parts.input_ohms = edge ? 475000.0 : 0.0;
            parts.input_farads = edge ? 500.0e-12 : 0.0;
            parts.treble_farads = mark_one ? 250.0e-12 : 750.0e-12;
            parts.slope_ohms = mark_one ? 250000.0 : 100000.0;
            parts.bass_farads = edge ? 0.047e-6 : 0.1e-6;
            parts.bass_on_treble_foot = edge;
            parts.middle_farads = 0.047e-6;
            parts.treble_pot_ohms = 250000.0;
            parts.foot_ohms = mode == SecondMode::Crunch ? 0.0 : 15000.0;
            parts.bass_pot_ohms = 250000.0;
            parts.middle_pot_ohms = 10000.0;
            parts.series_ohms = mark_one ? 120000.0 : 153000.0;
            parts.top_farads = 120.0e-12;
            parts.output_pot_ohms = 800000.0;
            parts.grid_farads =
                load.input_capacitance_farads() + (mode == SecondMode::Crunch ? 47.0e-12 : 0.0);
            return parts;
        }

        /// @brief Returns where V1B's grid taps the ladder: its top, or below the 330 kOhm.
        double ladder_position(SecondMode mode)
        {
            return mode == SecondMode::Crunch ? 470.0 / 800.0 : 1.0;
        }

        /// @brief Returns the divider into V3A, which rests in channel 1's Fat position.
        CoupledDividerComponents v3a_input_parts(const BiasedTriodeStage& source,
                                                 const BiasedTriodeStage& load)
        {
            CoupledDividerComponents parts{};
            parts.source = source.output_impedance();
            parts.coupling_farads = 0.047e-6;
            parts.coupled_shunt_ohms = 86200.0;
            parts.series_ohms = 2200000.0;
            parts.series_farads = 20.0e-12;
            parts.shunt_ohms = 279654.0;
            parts.grid_farads = load.input_capacitance_farads();
            return parts;
        }

        /// @brief Returns the master pot with the treble leg Edge and the Mark IK mode switch in.
        MasterControlComponents master_parts(SecondMode mode, const BiasedTriodeStage& source)
        {
            MasterControlComponents parts;
            parts.source = source.output_impedance();
            parts.coupling_farads = 0.047e-6;
            parts.series_ohms = 220000.0;
            if (mode != SecondMode::Crunch)
            {
                parts.leg_farads = 1.0e-9;
                parts.leg_ohms = mode == SecondMode::Edge ? 330000.0 : 103125.0;
            }
            parts.pot_ohms = 1000000.0;
            parts.load_ohms = K_EQUALIZER_INPUT_OHMS;
            parts.load_farads = K_EQUALIZER_INPUT_FARADS;
            return parts;
        }
    } // namespace

    SecondChannel::SecondChannel(AmplifierBench& bench, SecondMode mode)
        : v1a_(bench.build<BiasedTriodeStage>("V1A", v1a_parts(mode))),
          v2a_(bench.build<BiasedTriodeStage>("V2A", v2a_parts(mode))),
          v1b_(bench.build<BiasedTriodeStage>(
              "V1B",
              v1b_parts(Supply::K_E2, mode == SecondMode::Edge ? K_LEAN_BYPASS : K_FULL_BYPASS))),
          v3a_(bench.build<BiasedTriodeStage>("V3A",
                                              v3a_parts(Supply::K_C2, {100.0e-6, 0.0}, 1170000.0))),
          gain_(bench.build<GainControl>("Channel 2 gain", gain_parts(mode, v1a_, v2a_))),
          tone_(bench.build<ToneNetwork>("Channel 2 tone stack", tone_parts(mode, v2a_, v1b_))),
          v3a_input_(
              bench.build<CoupledDivider>("Channel 2 into V3A", v3a_input_parts(v1b_, v3a_))),
          master_(bench.build<MasterControl>("Channel 2 master", master_parts(mode, v3a_))),
          equalizer_(bench), ladder_position_(ladder_position(mode))
    {
    }

    std::uint32_t SecondChannel::switch_positions(const PanelValues& panel) const
    {
        return panel.is_on(Control::of_channel(1, ChannelControl::K_EQUALIZER)) ? 1u : 0u;
    }

    void SecondChannel::apply_switches(const PanelValues&)
    {
    }

    void SecondChannel::apply_knobs(const PanelValues& panel)
    {
        gain_.set_position(audio_control(panel, K_CHANNEL, ChannelControl::K_GAIN));
        ToneStackPositions positions = tone_positions(panel, K_CHANNEL);
        positions.volume = ladder_position_;
        tone_.set_positions(positions);
        master_.set_position(audio_control(panel, K_CHANNEL, ChannelControl::K_MASTER));
        equalizer_.apply(panel, 1);
    }

    void SecondChannel::process(const float* input, float* output, std::uint32_t samples)
    {
        for (std::uint32_t i = 0; i < samples; ++i)
        {
            const float first = gain_.process_sample(v1a_.process_sample(input[i]));
            const float second = tone_.process_sample(v2a_.process_sample(first));
            const float third = v3a_input_.process_sample(v1b_.process_sample(second));
            output[i] =
                equalizer_.process_sample(master_.process_sample(v3a_.process_sample(third)));
        }
    }

    void SecondChannel::reset()
    {
        for (BiasedTriodeStage* stage : {&v1a_, &v2a_, &v1b_, &v3a_})
        {
            stage->reset();
        }
        gain_.reset();
        tone_.reset();
        v3a_input_.reset();
        master_.reset();
        equalizer_.reset();
    }

    void SecondChannel::take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept
    {
        for (BiasedTriodeStage* stage : {&v1a_, &v2a_, &v1b_, &v3a_})
        {
            stage->take_newton_tally(into);
        }
    }
} // namespace SushiDSP::Mark5kParts
