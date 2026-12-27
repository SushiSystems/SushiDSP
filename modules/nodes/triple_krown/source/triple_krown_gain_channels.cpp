/**************************************************************************/
/* triple_krown_gain_channels.cpp                                         */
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
 * @file triple_krown_gain_channels.cpp
 * @brief Implements the networks channels 2 and 3 of the Triple Krown have in common.
 * @author Mustafa Garip & Sushi Systems
 */

#include "triple_krown_gain_channels.hpp"

#include <SushiDSP/foundation/circuits/potentiometer_taper.hpp>
#include <SushiDSP/foundation/circuits/stages/cathode_follower.hpp>

#include "triple_krown_parameters.hpp"

namespace SushiDSP::TripleKrownParts
{
    GainControlComponents gain_parts(bool tight, const BiasedTriodeStage& source,
                                     const BiasedTriodeStage& load)
    {
        GainControlComponents parts{};
        parts.source = source.output_impedance();
        parts.coupling_farads = tight ? 1.0e-9 : 0.02e-6;
        parts.series_ohms = 475000.0;
        parts.series_farads = 500.0e-12;
        parts.potentiometer_ohms = 1000000.0;
        parts.bright_farads = tight ? 930.0e-12 : 180.0e-12;
        parts.stopper_ohms = 475000.0;
        parts.grid_farads = load.input_capacitance_farads() + 20.0e-12;
        return parts;
    }

    CoupledDividerComponents interstage_parts(const BiasedTriodeStage& source,
                                              const BiasedTriodeStage& load)
    {
        CoupledDividerComponents parts{};
        parts.source = source.output_impedance();
        parts.coupling_farads = 0.002e-6;
        parts.series_ohms = 470000.0;
        parts.series_farads = 500.0e-12;
        parts.shunt_ohms = 1000000.0;
        parts.grid_farads = load.input_capacitance_farads();
        return parts;
    }

    LoadedToneStackComponents tone_stack_parts(double treble_farads)
    {
        LoadedToneStackComponents parts{};
        parts.source = FirstOrderImpedance::resistor(K_TRIODE12_AX7_FOLLOWER.output_ohms);
        parts.treble_farads = treble_farads;
        parts.slope_ohms = 39000.0;
        parts.bass_farads = 0.02e-6;
        parts.middle_farads = 0.02e-6;
        parts.treble_pot_ohms = 250000.0;
        parts.bass_pot_ohms = 1000000.0;
        parts.middle_pot_ohms = 25000.0;
        parts.middle_feed = MiddleFeed::Wiper;
        parts.wiper_shunt_ohms = 22000.0;
        parts.wiper_shunt_farads = 3.0e-9;
        parts.wiper_shunt_pot_ohms = 100000.0;
        parts.volume_pot_ohms = 1000000.0;
        parts.grid_leak_ohms = K_SEND_LEAK_OHMS;
        parts.grid_farads = K_SEND_FARADS;
        return parts;
    }

    ToneStackPositions tone_stack_positions(const PanelValues& panel, std::size_t channel)
    {
        const auto knob = [&panel, channel](std::size_t control)
        {
            return panel[Control::of_channel(channel, control)];
        };
        ToneStackPositions positions{};
        positions.treble = knob(ChannelControl::K_TREBLE);
        positions.middle = knob(ChannelControl::K_MIDDLE);
        positions.bass = audio_taper_position(knob(ChannelControl::K_BASS));
        positions.volume = audio_taper_position(knob(ChannelControl::K_MASTER));
        positions.wiper_shunt = knob(ChannelControl::K_PRESENCE);
        return positions;
    }

    double gain_position(const PanelValues& panel, std::size_t channel)
    {
        return audio_taper_position(panel[Control::of_channel(channel, ChannelControl::K_GAIN)]);
    }
} // namespace SushiDSP::TripleKrownParts
