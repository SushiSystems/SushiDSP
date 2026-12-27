/**************************************************************************/
/* hv4_output_deck.cpp                                                    */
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
 * @file hv4_output_deck.cpp
 * @brief Implements the deck every HV-4 channel ends in from the HV-4 dossier.
 * @author Mustafa Garip & Sushi Systems
 */

#include "hv4_output_deck.hpp"

#include <cmath>

#include <SushiDSP/foundation/circuits/amplifier/fitted_parts.hpp>
#include <SushiDSP/foundation/core/part_group.hpp>

#include "hv4_supplies.hpp"

namespace SushiDSP::Hv4Parts
{
    namespace
    {
        // Each "Section" below is one of the HV-4 dossier's; see modules/nodes/hv4/README.md.

        // Sections 3.5 and 6: the DC-coupled follower's gain is 0.986, its output corner 2.26 Hz.
        constexpr float K_CATHODE_FOLLOWER_GAIN = 0.986f;
        constexpr double K_FOLLOWER_HIGH_PASS_HZ = 2.26;

        // Sections 2 and 4: R42 470 kOhm into the 470 kOhm volume fixes a 470/(470+470) divider.
        constexpr float K_VOLUME_SERIES_DIVIDER = 0.5f;

        // Section 6: ch3 selected, R43 680 kOhm into the mix node's 48.1 kOhm, x0.0660, -23.6 dB.
        constexpr float K_LEAD_MIX_ATTENUATION = 0.0660f;

        /// @brief Channel 1's volume and leg, and those of the three others.
        constexpr VolumeParts K_CLEAN_VOLUME{470000.0, 470000.0, 56000.0, 226667.0};
        constexpr VolumeParts K_LEAD_VOLUME{470000.0, 470000.0, 680000.0, 48080.0};

        /// @brief Returns the volume and the leg with a person's changes.
        VolumeParts fitted(PartBench& bench, const std::string& group, VolumeParts drawn)
        {
            const PartGroup fit(bench, group);
            drawn.series_ohms =
                fit.resistor("series_resistor", "Series resistor", drawn.series_ohms);
            drawn.pot_ohms = fit.pot("pot", "Pot", drawn.pot_ohms);
            drawn.leg_ohms = fit.resistor("mix_resistor", "Mix resistor", drawn.leg_ohms);
            return drawn;
        }

        /// @brief Returns what reaches the mix node of the tone stack's output, the leg loading the
        /// volume pot's wiper.
        float loaded_mix_gain(const VolumeParts& parts, float volume)
        {
            const double load_ohms = parts.leg_ohms + parts.mix_ohms;
            const double below = volume * parts.pot_ohms;
            const double loaded = below * load_ohms / (below + load_ohms);
            return static_cast<float>(loaded /
                                      (parts.series_ohms + parts.pot_ohms - below + loaded) *
                                      parts.mix_ohms / load_ohms);
        }

        /// @brief Returns what a fully open volume and a leg that does not load it pass.
        double unloaded_divider(const VolumeParts& parts)
        {
            return parts.pot_ohms / (parts.series_ohms + parts.pot_ohms) * parts.mix_ohms /
                   (parts.leg_ohms + parts.mix_ohms);
        }
    } // namespace

    OutputDeck::OutputDeck(AmplifierBench& bench, const std::string& channel, const GridStage& v3a,
                           double grid_source_ohms, MixLeg leg)
        : loads_wiper_(leg != MixLeg::LeadUnloaded),
          volume_(fitted(bench.parts(), channel + " volume",
                         leg == MixLeg::Clean ? K_CLEAN_VOLUME : K_LEAD_VOLUME)),
          unloaded_change_(
              static_cast<float>(unloaded_divider(volume_) / unloaded_divider(K_LEAD_VOLUME))),
          grid_(bench.sample_rate(), v3a.corners, grid_source_ohms,
                grid_capacitance_farads(v3a.triode)),
          v3a_(make_triode_stage(v3a.triode)),
          tone_stack_(bench.sample_rate(), SushiDSP::fitted(bench.parts(), channel + " tone stack",
                                                            Hv4ToneStack::drawing()))
    {
        follower_high_pass_.set_first_order_high_pass(bench.sample_rate(), K_FOLLOWER_HIGH_PASS_HZ);
    }

    void OutputDeck::set_positions(const DeckPositions& positions)
    {
        if (std::fabs(positions.bass - applied_.bass) > K_COEFFICIENT_EPSILON)
        {
            tone_stack_.set_bass(positions.bass);
            applied_.bass = positions.bass;
        }
        if (std::fabs(positions.middle - applied_.middle) > K_COEFFICIENT_EPSILON)
        {
            tone_stack_.set_middle(positions.middle);
            applied_.middle = positions.middle;
        }
        if (std::fabs(positions.treble - applied_.treble) > K_COEFFICIENT_EPSILON)
        {
            tone_stack_.set_treble(positions.treble);
            applied_.treble = positions.treble;
        }
        mix_gain_ = loads_wiper_ ? loaded_mix_gain(volume_, positions.volume)
                                 : positions.volume * K_VOLUME_SERIES_DIVIDER *
                                       K_LEAD_MIX_ATTENUATION * unloaded_change_;
    }

    float OutputDeck::process_sample(float input)
    {
        const float plate = v3a_.process_sample(grid_.process_sample(input));
        const float follower = follower_high_pass_.process_sample(plate * K_CATHODE_FOLLOWER_GAIN);
        return tone_stack_.process_sample(follower) * mix_gain_;
    }

    void OutputDeck::reset()
    {
        grid_.reset();
        v3a_.reset();
        follower_high_pass_.reset();
        tone_stack_.reset();
    }
} // namespace SushiDSP::Hv4Parts
