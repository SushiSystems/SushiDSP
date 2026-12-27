/**************************************************************************/
/* jmc90_tone_deck.cpp                                                    */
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
 * @file jmc90_tone_deck.cpp
 * @brief Implements V1 and the tone stack from the factory's preamplifier drawing.
 * @author Mustafa Garip & Sushi Systems
 */

#include "jmc90_tone_deck.hpp"

#include <SushiDSP/foundation/circuits/networks/absent_parts.hpp>
#include <SushiDSP/foundation/circuits/potentiometer_taper.hpp>
#include <SushiDSP/foundation/circuits/stages/cathode_follower.hpp>

#include "jmc90_parameters.hpp"
#include "jmc90_supplies.hpp"

namespace SushiDSP::Jmc90Parts
{
    namespace
    {
        /// @brief V1a: 150 kOhm over 1.5 kOhm, 70.2 kOhm in and 220 kOhm from V1b's cathode.
        constexpr PlateFeedbackComponents K_V1{
            {K_SUPPLY_VOLTS, 150000.0, 1500.0, 0.0, 100000.0}, 70200.0, 1.0e10, 220000.0, false};

        /// @brief V1b's output capacitor.
        constexpr double K_COUPLING_FARADS = 0.1e-6;

        /// @brief Returns the stack: 0.1 uF in, 33 kOhm slope, 470 pF, two 22 nF and 470 kOhm
        /// twice.
        LoadedToneStackComponents tone_parts()
        {
            LoadedToneStackComponents parts{};
            parts.source = FirstOrderImpedance::bypassed(present_shunt_ohms(0.0), K_COUPLING_FARADS,
                                                         K_TRIODE12_AX7_FOLLOWER.output_ohms);
            parts.treble_farads = 470.0e-12;
            parts.slope_ohms = 33000.0;
            parts.bass_farads = 0.022e-6;
            parts.middle_farads = 0.022e-6;
            parts.treble_pot_ohms = 220000.0;
            parts.bass_pot_ohms = 1000000.0;
            parts.middle_pot_ohms = 22000.0;
            parts.middle_feed = MiddleFeed::Wiper;
            parts.series_ohms = 470000.0;
            parts.volume_pot_ohms = 470000.0;
            parts.grid_farads = 10.0e-12;
            return parts;
        }
    } // namespace

    ToneDeck::ToneDeck(AmplifierBench& bench)
        : v1_(fitted(bench.parts(), "V1", K_V1)),
          tone_(bench.build<LoadedToneStack>("Tone stack", tone_parts()))
    {
    }

    void ToneDeck::apply_knobs(const PanelValues& panel)
    {
        ToneStackPositions positions{};
        positions.treble = panel[Control::K_TREBLE];
        positions.middle = panel[Control::K_MIDDLE];
        positions.bass = audio_taper_position(panel[Control::K_BASS]);
        // The 470 kOhm to ground is a resistor, so its wiper stays at the top.
        positions.volume = 1.0;
        tone_.set_positions(positions);
    }

    float ToneDeck::process_sample(float input)
    {
        const float follower =
            v1_.process_sample(input) * static_cast<float>(K_TRIODE12_AX7_FOLLOWER.gain);
        return held_by_rails(tone_.process_sample(follower));
    }

    void ToneDeck::reset()
    {
        v1_.reset();
        tone_.reset();
    }
} // namespace SushiDSP::Jmc90Parts
