/**************************************************************************/
/* mark5k_power.cpp                                                       */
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
 * @file mark5k_power.cpp
 * @brief Implements the Mark VK's power amplifier from its factory schematic.
 * @author Mustafa Garip & Sushi Systems
 */

#include "mark5k_power.hpp"

#include "mark5k_parameters.hpp"
#include "mark5k_supplies.hpp"
#include "mark5k_third_channel.hpp"

namespace SushiDSP::Mark5kParts
{
    namespace
    {
        /// @brief V9 and V10, 6L6GC at 448 V and -51 V, driven through 2.2 kOhm.
        constexpr PowerTubePreset K_INNER_PAIR{37000.0f,
                                               220000.0f,
                                               -51.0f,
                                               5.52f,
                                               K_PENTODE_EL34_GRID_CONDUCTION,
                                               PlateSwing{36.0f, 281.5f}};

        /// @brief V7 and V8, whose 150 kOhm stoppers and 2.2 MOhm leaks lift the bias.
        constexpr PowerTubePreset K_OUTER_PAIR{187000.0f,
                                               2350000.0f,
                                               -47.7f,
                                               5.90f,
                                               K_PENTODE_EL34_GRID_CONDUCTION,
                                               PlateSwing{48.0f, 281.5f}};

        /// @brief V7 and V9 on their 360 ohm cathode resistors, the 10 W position.
        constexpr PowerTubePreset K_SINGLE_ENDED{37000.0f,
                                                 220000.0f,
                                                 -20.0f,
                                                 13.5f,
                                                 K_PENTODE_EL34_GRID_CONDUCTION,
                                                 PlateSwing{255.0f, 270.0f}};

        /// @brief The tube halves each wattage runs: all four tubes, V7 and V8, or one side.
        constexpr std::uint32_t K_RUNNING_HALVES[] = {0b00001111u, 0b11000000u, 0b00010000u};

        /// @brief The corner 250 pF between the plates gives the inverter on channels 1 and 2.
        constexpr double K_DARK_INVERTER_HZ = 10500.0;

        /// @brief The corner 75 pF and 120 pF give it on channel 3.
        constexpr double K_LEAD_INVERTER_HZ = 19500.0;

        /// @brief Each channel's presence rheostat; the sheet names no value.
        constexpr double K_PRESENCE_POT_OHMS = 100000.0;

        /// @brief The 56 kOhm beside 5 nF in the feedback, and the resistors in series with it.
        constexpr double K_FEEDBACK_OHMS = 56000.0, K_FEEDBACK_FARADS = 5.0e-9;
        constexpr double K_FEEDBACK_SERIES_OHMS = 3300.0, K_SECOND_SERIES_OHMS = 2700.0;

        /// @brief The 1 nF Extreme puts in the feedback, in series with the 5 nF, and the
        /// resistance that stands for its leakage.
        constexpr double K_EXTREME_FARADS = 0.833e-9, K_EXTREME_LEAK_OHMS = 1.0e7;

        /// @brief Returns the feedback's series arm for one channel, mode and presence.
        FirstOrderImpedance feedback_arm(const PanelValues& panel, std::size_t channel)
        {
            const double presence =
                K_FEEDBACK_SERIES_OHMS + (channel == 1 ? K_SECOND_SERIES_OHMS : 0.0) +
                K_PRESENCE_POT_OHMS * audio_control(panel, channel, ChannelControl::K_PRESENCE);
            const bool extreme =
                channel == 2 &&
                panel.choice(Control::of_channel(channel, ChannelControl::K_MODE)) ==
                    static_cast<std::uint32_t>(ThirdMode::Extreme);
            return extreme ? FirstOrderImpedance::bypassed(K_EXTREME_LEAK_OHMS, K_EXTREME_FARADS,
                                                           presence)
                           : FirstOrderImpedance::bypassed(K_FEEDBACK_OHMS, K_FEEDBACK_FARADS,
                                                           presence);
        }
    } // namespace

    PowerAmplifierComponents power_amplifier_parts()
    {
        PowerAmplifierComponents parts{};
        parts.inverter = {Supply::K_C3, 82000.0, 91000.0,  220000.0, 470.0,
                          26800.0,      22000.0, 100000.0, 4000.0,   150000.0};
        // The outer pair swings the transformer further alone than beside the inner pair.
        parts.tube_pairs = {{K_INNER_PAIR, 0.62f, PowerTubeKind::Type6L6GC, "Inner pair"},
                            {K_OUTER_PAIR, 0.38f, PowerTubeKind::EL34, "Outer pair"},
                            {K_SINGLE_ENDED, 0.33f, PowerTubeKind::Type6L6GC, "Inner pair"},
                            {K_OUTER_PAIR, 0.707f, PowerTubeKind::EL34, "Outer pair"}};
        parts.transformer = {60.0f, 8000.0f, 0.3f};
        parts.supplies = {{0.20f, 0.045f, 1.0f}, {0.30f, 0.07f, 0.97f}, {0.10f, 0.07f, 0.93f}};
        parts.speaker = {100.0, 3.5, 1.6, 1500.0, 2.8};
        parts.forward_gain = 18.0;
        return parts;
    }

    PowerAmplifierSettings power_amplifier_settings(const PanelValues& panel)
    {
        const std::size_t channel = panel.choice(Control::K_CHANNEL);
        const std::uint32_t wattage =
            panel.choice(Control::of_channel(channel, ChannelControl::K_POWER));
        PowerAmplifierSettings settings;
        settings.feedback = {feedback_arm(panel, channel),
                             FirstOrderImpedance::bypassed(3300.0, 0.047e-6, 1500.0)};
        settings.inverter_low_pass_hz = channel == 2 ? K_LEAD_INVERTER_HZ : K_DARK_INVERTER_HZ;
        settings.supply = wattage;
        settings.halves = K_RUNNING_HALVES[wattage];
        return settings;
    }
} // namespace SushiDSP::Mark5kParts
