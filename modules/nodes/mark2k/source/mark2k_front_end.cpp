/**************************************************************************/
/* mark2k_front_end.cpp                                                   */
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
 * @file mark2k_front_end.cpp
 * @brief Implements the Mark IIK's first two stages from its factory schematic.
 * @author Mustafa Garip & Sushi Systems
 */

#include "mark2k_front_end.hpp"

#include <utility>

#include <SushiDSP/foundation/circuits/potentiometer_taper.hpp>

#include "mark2k_parameters.hpp"
#include "mark2k_supplies.hpp"

namespace SushiDSP::Mark2kParts
{
    namespace
    {
        /// @brief The output resistance of a guitar pickup and its volume pot at rest.
        constexpr double K_GUITAR_SOURCE_OHMS = 10000.0;

        /// @brief V1A's cathode with Bass Shift pushed in and pulled.
        constexpr CathodeBypass K_TIGHT_BYPASS{0.47e-6, 0.0}, K_SHIFTED_BYPASS{15.47e-6, 0.0};

        /// @brief V1A: 150 kOhm from D over 1.5 kOhm.
        constexpr BiasedTriodeComponents K_V1A{
            {Supply::K_D, 150000.0, 1500.0, 0.0}, K_TIGHT_BYPASS, K_GUITAR_SOURCE_OHMS, 75000.0};

        /// @brief V1B: 100 kOhm from D over 1.5 kOhm and 15 uF.
        constexpr BiasedTriodeComponents K_V1B{
            {Supply::K_D, 100000.0, 1500.0, 0.0}, {15.0e-6, 0.0}, 150000.0, 98000.0};

        /// @brief Returns V1A's bypass for one position of Bass Shift.
        constexpr const CathodeBypass& v1a_bypass(bool bass_shifted)
        {
            return bass_shifted ? K_SHIFTED_BYPASS : K_TIGHT_BYPASS;
        }

        /// @brief The positions of the three switches, as bits of a stack's index.
        constexpr std::size_t K_TREBLE_SHIFTED = 1, K_BRIGHT = 2, K_BASS_SHIFTED = 4;

        /// @brief Returns the stack with Volume 1 for one position of the three switches.
        LoadedToneStackComponents stack_parts(std::size_t switches, const BiasedTriodeStage& source,
                                              const BiasedTriodeStage& load)
        {
            LoadedToneStackComponents parts{};
            parts.source = source.output_impedance(v1a_bypass((switches & K_BASS_SHIFTED) != 0));
            parts.treble_farads = (switches & K_TREBLE_SHIFTED) != 0 ? 1000.0e-12 : 250.0e-12;
            parts.slope_ohms = 100000.0;
            parts.bass_farads = 0.1e-6;
            parts.middle_farads = 0.047e-6;
            parts.treble_pot_ohms = 250000.0;
            parts.bass_pot_ohms = 250000.0;
            parts.middle_pot_ohms = 10000.0;
            parts.middle_feed = MiddleFeed::TrackTop;
            parts.volume_pot_ohms = 1000000.0;
            parts.bright_farads = (switches & K_BRIGHT) != 0 ? 180.0e-12 : 0.0;
            parts.grid_farads = load.input_capacitance_farads();
            return parts;
        }

        /// @brief Builds one stack per position of the three switches.
        template <std::size_t... Switches>
        std::array<LoadedToneStack, sizeof...(Switches)>
        make_stacks(AmplifierBench& bench, const BiasedTriodeStage& source,
                    const BiasedTriodeStage& load, std::index_sequence<Switches...>)
        {
            return {
                bench.build<LoadedToneStack>("Tone stack", stack_parts(Switches, source, load))...};
        }
    } // namespace

    FrontEnd::FrontEnd(AmplifierBench& bench)
        : v1a_(bench.build<BiasedTriodeStage>("V1A", K_V1A)),
          v1b_(bench.build<BiasedTriodeStage>("V1B", K_V1B)),
          stacks_(make_stacks(bench, v1a_, v1b_, std::make_index_sequence<K_STACK_COUNT>{}))
    {
    }

    void FrontEnd::apply_switches(const PanelValues& panel, bool treble_shifted)
    {
        const bool bass_shifted = panel.is_on(Control::K_BASS_SHIFT);
        v1a_.set_bypass(v1a_bypass(bass_shifted));
        stack_ = (treble_shifted ? K_TREBLE_SHIFTED : 0) |
                 (panel.is_on(Control::K_BRIGHT) ? K_BRIGHT : 0) |
                 (bass_shifted ? K_BASS_SHIFTED : 0);
    }

    void FrontEnd::apply_knobs(const PanelValues& panel)
    {
        ToneStackPositions positions{};
        positions.treble = audio_taper_position(panel[Control::K_TREBLE]);
        positions.middle = audio_taper_position(panel[Control::K_MIDDLE]);
        positions.bass = audio_taper_position(panel[Control::K_BASS]);
        positions.volume = audio_taper_position(panel[Control::K_VOLUME_1]);
        stacks_[stack_].set_positions(positions);
    }

    void FrontEnd::reset()
    {
        v1a_.reset();
        v1b_.reset();
        for (LoadedToneStack& stack : stacks_)
        {
            stack.reset();
        }
    }

    void FrontEnd::take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept
    {
        v1a_.take_newton_tally(into);
        v1b_.take_newton_tally(into);
    }
} // namespace SushiDSP::Mark2kParts
