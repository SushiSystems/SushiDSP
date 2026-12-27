/**************************************************************************/
/* mark5k_first_channel.cpp                                               */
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
 * @file mark5k_first_channel.cpp
 * @brief Implements channel 1 of the Mark VK from its factory schematic.
 * @author Mustafa Garip & Sushi Systems
 */

#include "mark5k_first_channel.hpp"

#include "mark5k_supplies.hpp"

namespace SushiDSP::Mark5kParts
{
    namespace
    {
        constexpr std::size_t K_CHANNEL = 0;

        /// @brief V1A: 100 kOhm from E over 1.5 kOhm.
        constexpr BiasedTriodeComponents K_V1A{
            {Supply::K_E1, 100000.0, 1500.0, 0.0}, K_FULL_BYPASS, K_GUITAR_SOURCE_OHMS, 40000.0};

        /// @brief V3B: 120 kOhm from E over 1 kOhm.
        constexpr BiasedTriodeComponents K_V3B{
            {Supply::K_E1, 120000.0, 1000.0, 0.0}, {15.0e-6, 0.0}, 40000.0, 30000.0};

        /// @brief Returns the tone stack with the 82 kOhm and 0.15 uF leg on V1A's plate.
        ToneNetworkComponents tone_parts(FirstMode mode, const BiasedTriodeStage& source,
                                         const BiasedTriodeStage& load)
        {
            const bool tweed = mode == FirstMode::Tweed;
            ToneNetworkComponents parts;
            parts.source = source.output_impedance();
            parts.shelf_ohms = 82000.0;
            parts.shelf_farads = 0.15e-6;
            parts.treble_farads = 250.0e-12;
            parts.slope_ohms = 100000.0;
            parts.bass_farads = 0.1e-6;
            parts.middle_farads = 0.047e-6;
            parts.treble_pot_ohms = 250000.0;
            parts.bass_pot_ohms = 250000.0;
            parts.middle_pot_ohms = 10000.0;
            parts.output_pot_ohms = 1000000.0;
            parts.bright_farads = 120.0e-12;
            parts.wiper_shunt_ohms = tweed ? 0.0 : 475000.0;
            parts.stopper_ohms = tweed ? 0.0 : 100000.0;
            parts.grid_farads = load.input_capacitance_farads();
            return parts;
        }

        /// @brief Returns one mode's divider into V3A, the reverb return's 475 kOhm in its shunt.
        CoupledDividerComponents v3a_input_parts(FirstMode mode, const BiasedTriodeStage& source,
                                                 const BiasedTriodeStage& load)
        {
            CoupledDividerComponents parts{};
            parts.source = source.output_impedance();
            parts.coupling_farads = 0.047e-6;
            parts.coupled_shunt_ohms = 86200.0; // 100 kOhm beside the reverb send's 625 kOhm.
            switch (mode)
            {
            case FirstMode::Clean:
                parts.series_ohms = 3300000.0;
                parts.series_farads = 20.0e-12;
                parts.shunt_ohms = 475000.0;
                break;
            case FirstMode::Fat:
                parts.series_ohms = 2200000.0;
                parts.series_farads = 20.0e-12;
                parts.shunt_ohms = 279654.0; // 475 kOhm beside 680 kOhm.
                break;
            case FirstMode::Tweed:
                parts.series_ohms = 475000.0;
                parts.series_farads = 500.0e-12;
                parts.shunt_ohms = 415231.0; // 475 kOhm beside 3.3 MOhm.
                parts.shunt_farads = 180.0e-12;
                break;
            }
            parts.grid_farads = load.input_capacitance_farads();
            return parts;
        }

        /// @brief Returns the shunt master, whose series resistor the Bold switch halves.
        MasterControlComponents master_parts(bool bold, const BiasedTriodeStage& source,
                                             const BiasedTriodeStage& load)
        {
            MasterControlComponents parts;
            parts.wiring = MasterWiring::Rheostat;
            parts.source = source.output_impedance();
            parts.coupling_farads = 0.047e-6;
            parts.series_ohms = 47000.0 + (bold ? 75000.0 : 150000.0);
            parts.pot_ohms = 100000.0;
            parts.load_ohms = 47000.0;
            parts.load_farads = load.input_capacitance_farads();
            return parts;
        }

        /// @brief Returns the pad behind V3B, 10 kOhm heavier in Tweed.
        CoupledDividerComponents send_parts(FirstMode mode, const BiasedTriodeStage& source)
        {
            CoupledDividerComponents parts{};
            parts.source = source.output_impedance();
            parts.coupling_farads = 0.047e-6;
            parts.series_ohms = 22000.0;
            parts.shunt_ohms = mode == FirstMode::Tweed ? 4505.5 : 8200.0;
            parts.shunt_farads = 250.0e-12;
            parts.grid_leak_ohms = K_EQUALIZER_INPUT_OHMS;
            parts.grid_farads = K_EQUALIZER_INPUT_FARADS;
            return parts;
        }
    } // namespace

    FirstChannel::FirstChannel(AmplifierBench& bench, FirstMode mode)
        : v1a_(bench.build<BiasedTriodeStage>("V1A", K_V1A)),
          v1b_(bench.build<BiasedTriodeStage>("V1B", v1b_parts(Supply::K_E1, K_FULL_BYPASS))),
          v3a_(bench.build<BiasedTriodeStage>("V3A",
                                              v3a_parts(Supply::K_C1, {100.0e-6, 0.0}, 208000.0))),
          v3b_(bench.build<BiasedTriodeStage>("V3B", K_V3B)),
          tone_(bench.build<ToneNetwork>("Channel 1 tone stack", tone_parts(mode, v1a_, v1b_))),
          v3a_input_(
              bench.build<CoupledDivider>("Channel 1 into V3A", v3a_input_parts(mode, v1b_, v3a_))),
          masters_{bench.build<MasterControl>("Channel 1 master", master_parts(false, v3a_, v3b_)),
                   bench.build<MasterControl>("Channel 1 master", master_parts(true, v3a_, v3b_))},
          send_(bench.build<CoupledDivider>("Channel 1 send", send_parts(mode, v3b_))),
          equalizer_(bench)
    {
    }

    std::uint32_t FirstChannel::switch_positions(const PanelValues& panel) const
    {
        return (panel.is_on(Control::K_BOLD) ? 1u : 0u) |
               (panel.is_on(Control::of_channel(0, ChannelControl::K_EQUALIZER)) ? 2u : 0u);
    }

    void FirstChannel::apply_switches(const PanelValues& panel)
    {
        bold_ = panel.is_on(Control::K_BOLD) ? 1 : 0;
    }

    void FirstChannel::apply_knobs(const PanelValues& panel)
    {
        ToneStackPositions positions = tone_positions(panel, K_CHANNEL);
        positions.volume = audio_control(panel, K_CHANNEL, ChannelControl::K_GAIN);
        tone_.set_positions(positions);
        masters_[bold_].set_position(audio_control(panel, K_CHANNEL, ChannelControl::K_MASTER));
        equalizer_.apply(panel, 0);
    }

    void FirstChannel::process(const float* input, float* output, std::uint32_t samples)
    {
        MasterControl& master = masters_[bold_];
        for (std::uint32_t i = 0; i < samples; ++i)
        {
            const float first = tone_.process_sample(v1a_.process_sample(input[i]));
            const float second = v3a_input_.process_sample(v1b_.process_sample(first));
            const float third = master.process_sample(v3a_.process_sample(second));
            output[i] = equalizer_.process_sample(send_.process_sample(v3b_.process_sample(third)));
        }
    }

    void FirstChannel::reset()
    {
        for (BiasedTriodeStage* stage : {&v1a_, &v1b_, &v3a_, &v3b_})
        {
            stage->reset();
        }
        tone_.reset();
        v3a_input_.reset();
        for (MasterControl& master : masters_)
        {
            master.reset();
        }
        send_.reset();
        equalizer_.reset();
    }

    void FirstChannel::take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept
    {
        for (BiasedTriodeStage* stage : {&v1a_, &v1b_, &v3a_, &v3b_})
        {
            stage->take_newton_tally(into);
        }
    }
} // namespace SushiDSP::Mark5kParts
