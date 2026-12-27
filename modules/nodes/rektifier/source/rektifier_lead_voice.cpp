/**************************************************************************/
/* rektifier_lead_voice.cpp                                               */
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
 * @file rektifier_lead_voice.cpp
 * @brief Implements channels 2 and 3 of the Rektifier from their factory schematic.
 * @author Mustafa Garip & Sushi Systems
 */

#include "rektifier_lead_voice.hpp"

#include <string>

#include <SushiDSP/foundation/circuits/potentiometer_taper.hpp>
#include <SushiDSP/foundation/circuits/stages/cathode_follower.hpp>

#include "rektifier_parameters.hpp"
#include "rektifier_supplies.hpp"

namespace SushiDSP::Rektifiers
{
    namespace
    {
        /// @brief V2a: 100 kOhm from D over 1.8 kOhm, driven through its 475 kOhm stopper.
        constexpr BiasedTriodeComponents K_V2A{
            {Supply::K_D, 100000.0, 1800.0, 0.0}, K_SHARED_BYPASS, 475000.0, 1400000.0};

        /// @brief V2b: 100 kOhm from D over a bare 39 kOhm, the cold clipper.
        constexpr BiasedTriodeComponents K_V2B{
            {Supply::K_D, 100000.0, 39000.0, 0.0}, {}, 340000.0, 200000.0};

        /// @brief V3a: 220 kOhm from C over 1.8 kOhm, with V3b's 100 kOhm follower on its plate.
        constexpr BiasedTriodeComponents K_V3A{
            {Supply::K_C, 220000.0, 1800.0, 0.0, 100000.0}, K_SHARED_BYPASS, 290000.0};

        /// @brief Returns the gain pot's network, which Raw leaves on its 2.2 MOhm path alone.
        GainControlComponents gain_parts(LeadMode mode, const BiasedTriodeStage& source,
                                         const BiasedTriodeStage& load)
        {
            const bool raw = mode == LeadMode::Raw;
            GainControlComponents parts{};
            parts.source = source.output_impedance();
            parts.coupling_farads = 0.02e-6;
            parts.coupled_shunt_ohms = 2200000.0;
            parts.series_ohms = raw ? 2200000.0 : 519444.0; // 2.2 MOhm beside 680 kOhm.
            parts.series_farads = raw ? 82.0e-12 : 2082.0e-12;
            parts.potentiometer_ohms = 250000.0;
            parts.bright_farads = 1.0e-9;
            parts.stopper_ohms = 475000.0;
            parts.grid_farads = load.input_capacitance_farads() + 20.0e-12;
            return parts;
        }

        /// @brief Returns the network from V2a to V2b.
        CoupledDividerComponents v2b_input_parts(const BiasedTriodeStage& source,
                                                 const BiasedTriodeStage& load)
        {
            CoupledDividerComponents parts{};
            parts.source = source.output_impedance();
            parts.coupling_farads = 0.02e-6;
            parts.stopper_ohms = 475000.0;
            parts.grid_leak_ohms = 1000000.0;
            parts.grid_farads = load.input_capacitance_farads();
            return parts;
        }

        /// @brief Returns the network from V2b, with its plate's 1 nF, to V3a.
        CoupledDividerComponents v3a_input_parts(const BiasedTriodeStage& source,
                                                 const BiasedTriodeStage& load)
        {
            CoupledDividerComponents parts{};
            parts.source = source.output_impedance();
            parts.source_farads = 1.0e-9;
            parts.coupling_farads = 0.02e-6;
            parts.shunt_ohms = 330000.0;
            parts.stopper_ohms = 220000.0;
            parts.grid_farads = load.input_capacitance_farads();
            return parts;
        }

        /// @brief Returns what one of a channel's own places is called.
        std::string group_of(LeadChannel channel, const char* place)
        {
            return (channel == LeadChannel::Two ? "Channel 2 " : "Channel 3 ") + std::string(place);
        }

        /// @brief Reports whether the presence pot stands in the passive leg, not in the feedback.
        bool presence_is_passive(LeadChannel channel, LeadMode mode)
        {
            return channel == LeadChannel::Two ? mode == LeadMode::Raw : mode == LeadMode::Modern;
        }

        /// @brief Returns the tone stack, the presence leg and the master.
        LoadedToneStackComponents tone_stack_parts(LeadChannel channel, LeadMode mode)
        {
            const bool third = channel == LeadChannel::Three;
            const bool third_modern = third && mode == LeadMode::Modern;
            LoadedToneStackComponents parts{};
            parts.source = FirstOrderImpedance::resistor(K_TRIODE12_AX7_FOLLOWER.output_ohms);
            parts.treble_farads = third_modern ? 680.0e-12 : 500.0e-12;
            parts.slope_ohms = 47000.0;
            parts.bass_farads = 0.02e-6;
            parts.middle_farads = 0.02e-6;
            parts.treble_pot_ohms = 250000.0;
            parts.bass_pot_ohms = 1000000.0;
            parts.middle_pot_ohms = 25000.0;
            parts.middle_feed = MiddleFeed::Wiper;
            parts.wiper_shunt_ohms = third ? 22000.0 : 33000.0;
            parts.wiper_shunt_farads = 3.0e-9;
            if (presence_is_passive(channel, mode))
            {
                parts.wiper_shunt_pot_ohms = third ? 100000.0 : 25000.0;
            }
            parts.volume_pot_ohms = 1000000.0;
            parts.grid_leak_ohms = K_INVERTER_GRID_LEAK_OHMS;
            parts.grid_farads = K_INVERTER_GRID_FARADS + (third ? 10.0e-12 : 0.0);
            return parts;
        }
    } // namespace

    LeadVoice::LeadVoice(AmplifierBench& bench, LeadChannel channel, LeadMode mode)
        : first_control_(Control::of_channel(channel == LeadChannel::Two ? 1 : 2, 0)),
          v1a_(bench.build<BiasedTriodeStage>("V1A", K_V1A)),
          v2a_(bench.build<BiasedTriodeStage>("V2A", K_V2A)),
          v2b_(bench.build<BiasedTriodeStage>("V2B", K_V2B)),
          v3a_(bench.build<BiasedTriodeStage>("V3A", K_V3A)),
          gain_(bench.build<GainControl>(group_of(channel, "gain"), gain_parts(mode, v1a_, v2a_))),
          v2b_input_(bench.build<CoupledDivider>("Into V2B", v2b_input_parts(v2a_, v2b_))),
          v3a_input_(bench.build<CoupledDivider>("Into V3A", v3a_input_parts(v2b_, v3a_))),
          tone_stack_(bench.build<LoadedToneStack>(group_of(channel, "tone stack"),
                                                   tone_stack_parts(channel, mode)))
    {
    }

    std::uint32_t LeadVoice::switch_positions(const PanelValues&) const
    {
        return 0;
    }

    void LeadVoice::apply_switches(const PanelValues&)
    {
    }

    void LeadVoice::apply_knobs(const PanelValues& panel)
    {
        gain_.set_position(audio_taper_position(panel[first_control_ + ChannelControl::K_GAIN]));

        ToneStackPositions positions{};
        positions.treble = panel[first_control_ + ChannelControl::K_TREBLE];
        positions.middle = panel[first_control_ + ChannelControl::K_MIDDLE];
        positions.bass = audio_taper_position(panel[first_control_ + ChannelControl::K_BASS]);
        positions.volume = audio_taper_position(panel[first_control_ + ChannelControl::K_MASTER]);
        positions.wiper_shunt = panel[first_control_ + ChannelControl::K_PRESENCE];
        tone_stack_.set_positions(positions);
    }

    void LeadVoice::process(const float* input, float* output, std::uint32_t samples)
    {
        const float follower_gain = static_cast<float>(K_TRIODE12_AX7_FOLLOWER.gain);
        for (std::uint32_t i = 0; i < samples; ++i)
        {
            const float first = gain_.process_sample(v1a_.process_sample(input[i]));
            const float second = v2b_input_.process_sample(v2a_.process_sample(first));
            const float third = v3a_input_.process_sample(v2b_.process_sample(second));
            output[i] = tone_stack_.process_sample(v3a_.process_sample(third) * follower_gain);
        }
    }

    void LeadVoice::reset()
    {
        v1a_.reset();
        v2a_.reset();
        v2b_.reset();
        v3a_.reset();
        gain_.reset();
        v2b_input_.reset();
        v3a_input_.reset();
        tone_stack_.reset();
    }

    void LeadVoice::take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept
    {
        v1a_.take_newton_tally(into);
        v2a_.take_newton_tally(into);
        v2b_.take_newton_tally(into);
        v3a_.take_newton_tally(into);
    }
} // namespace SushiDSP::Rektifiers
