/**************************************************************************/
/* rektifier_power.cpp                                                    */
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
 * @file rektifier_power.cpp
 * @brief Implements the Rektifier's power amplifier from its factory schematic.
 * @author Mustafa Garip & Sushi Systems
 */

#include "rektifier_power.hpp"

#include <vector>

#include "rektifier_lead_voice.hpp"
#include "rektifier_parameters.hpp"
#include "rektifier_supplies.hpp"

namespace SushiDSP::Rektifiers
{
    namespace
    {
        /// @brief One pair of 6L6GC at 472 V and -52 V: 50 W into 4.2 kOhm plate to plate, 35 mA
        /// at idle.
        constexpr PowerTubePreset K_POWER_6L6_GC{37000.0f,
                                                 220000.0f,
                                                 -52.0f,
                                                 5.52f,
                                                 K_PENTODE_EL34_GRID_CONDUCTION,
                                                 PlateSwing{36.8f, 287.3f}};

        /// @brief The feedback resistor from the 8 ohm tap.
        constexpr double K_FEEDBACK_OHMS = 47000.0;

        /// @brief The inverter's 4.7 kOhm tail foot with the 10 kOhm and the cathodes above it.
        constexpr double K_FEEDBACK_NODE_OHMS = 3300.0;

        /// @brief The capacitor the presence rheostats shunt the node through.
        constexpr double K_PRESENCE_FARADS = 0.1e-6;

        /// @brief The presence rheostats of channels 2 and 3.
        constexpr double K_PRESENCE_POT_OHMS[] = {25000.0, 100000.0};

        /// @brief Returns the output of one pair of tubes over the model's 100 or 150 W.
        float one_pair_share(RektifierModel model)
        {
            return model == RektifierModel::Triple ? 0.5774f : 0.7071f;
        }

        /// @brief The tube halves each position of a channel's power switch runs.
        constexpr std::uint32_t K_RUNNING_HALVES[] = {0b0011u, 0b1100u};

        /// @brief Returns the four supplies: silicon bold and spongy, then tube bold and spongy.
        std::vector<SupplySag> supplies(RektifierModel model)
        {
            // A third 5U4 and a larger transformer hold the Triple's supply up.
            const float share = model == RektifierModel::Triple ? 0.75f : 1.0f;
            return {{0.18f * share, 0.04f, 1.0f},
                    {0.26f * share, 0.06f, 0.88f},
                    {0.30f * share, 0.07f, 0.94f},
                    {0.40f * share, 0.09f, 0.83f}};
        }

        /// @brief Reports whether a channel's presence stands in the feedback and not in its own
        /// tone stack.
        bool presence_is_in_feedback(std::size_t channel, LeadMode mode)
        {
            return channel == 1 ? mode != LeadMode::Raw : mode != LeadMode::Modern;
        }
    } // namespace

    PowerAmplifierComponents power_amplifier_parts(RektifierModel model)
    {
        PowerAmplifierComponents parts{};
        parts.inverter = {Supply::K_C, 82000.0,  91000.0,   220000.0, 470.0,
                          14700.0,     100000.0, 1000000.0, 3300.0,   1000000.0};
        parts.tube_pairs = {
            {K_POWER_6L6_GC, 1.0f, PowerTubeKind::Type6L6GC, "Power tubes"},
            {K_POWER_6L6_GC, one_pair_share(model), PowerTubeKind::Type6L6GC, "Power tubes"}};
        parts.transformer = {60.0f, 8000.0f, 0.3f};
        parts.supplies = supplies(model);
        parts.speaker = {100.0, 3.5, 1.6, 1500.0, 2.8};
        parts.forward_gain = 19.0;
        return parts;
    }

    PowerAmplifierSettings power_amplifier_settings(const PanelValues& panel)
    {
        PowerAmplifierSettings settings;
        settings.feedback = {FirstOrderImpedance::resistor(K_FEEDBACK_OHMS),
                             FirstOrderImpedance::resistor(K_FEEDBACK_NODE_OHMS)};
        const std::size_t channel = panel.choice(Control::K_CHANNEL);
        settings.supply =
            2 * panel.choice(Control::of_channel(channel, ChannelControl::K_RECTIFIER)) +
            panel.choice(Control::K_POWER);
        settings.halves =
            K_RUNNING_HALVES[panel.choice(Control::of_channel(channel, ChannelControl::K_WATTAGE))];
        if (channel == 0)
        {
            return settings;
        }
        const auto mode = static_cast<LeadMode>(
            panel.choice(Control::of_channel(channel, ChannelControl::K_MODE)));
        settings.feedback_closed = mode != LeadMode::Modern;
        if (presence_is_in_feedback(channel, mode))
        {
            const double knob = panel[Control::of_channel(channel, ChannelControl::K_PRESENCE)];
            settings.feedback.shunt =
                FirstOrderImpedance::shunted(K_FEEDBACK_NODE_OHMS, K_PRESENCE_FARADS,
                                             (1.0 - knob) * K_PRESENCE_POT_OHMS[channel - 1]);
        }
        return settings;
    }
} // namespace SushiDSP::Rektifiers
