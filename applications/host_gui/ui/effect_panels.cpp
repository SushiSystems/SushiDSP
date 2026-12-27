/**************************************************************************/
/* effect_panels.cpp                                                      */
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
 * @file effect_panels.cpp
 * @brief Lays out the front panel of every pedal and rack unit.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/effect_panels.hpp"

#include <SushiDSP/nodes/dt3/dt3_delay.hpp>
#include <SushiDSP/nodes/fet_limiter/fet_limiter.hpp>
#include <SushiDSP/nodes/noise_gate/noise_gate.hpp>
#include <SushiDSP/nodes/pitch_shifter/pitch_shifter.hpp>
#include <SushiDSP/nodes/program_eq/program_eq.hpp>
#include <SushiDSP/nodes/tubedreamer/tube_dreamer.hpp>

#include "ui/panel_rows.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the size of a rack unit's front.
        constexpr Vec2 K_RACK_SIZE{K_WIDE_FRONT, 280.0f};

        /// @brief Starts a pedal.
        PanelDescriptor pedal(const char* id, const PanelSkin& skin)
        {
            PanelDescriptor panel{id, PanelShape::Pedal, K_PEDAL_SIZE, 0.0f, skin, {}};
            panel.caption_size = K_PEDAL_CAPTION;
            return panel;
        }

        /// @brief Builds the Tube Dreamer: the tone knob above and between the drive and the
        /// level, with the host's trim under it.
        PanelDescriptor tube_dreamer()
        {
            PanelDescriptor panel =
                pedal(SushiDSP::tube_dreamer_descriptor().id,
                      {rgba(88, 130, 60), rgba(88, 130, 60), rgba(118, 160, 84), rgba(72, 108, 48),
                       rgba(250, 247, 232), rgba(250, 247, 232)});
            place_row(panel.controls, {56.0f, 164.0f, 84.0f, 124.0f},
                      {{"drive", "Drive", 23.0f}, {"level", "Level", 23.0f}});
            place_row(panel.controls, {110.0f, 110.0f, 66.0f, 96.0f}, {{"tone", "Tone", 15.0f}});
            place_row(panel.controls, {110.0f, 110.0f, 128.0f, 154.0f},
                      {{"input_trim", "Trim", 12.0f}});
            return panel;
        }

        /// @brief Builds the DT-3: four knobs in a row, the last of which chooses the delay range.
        PanelDescriptor dt3()
        {
            PanelDescriptor panel =
                pedal(SushiDSP::dt3_descriptor().id,
                      {rgba(228, 218, 199), rgba(228, 218, 199), rgba(243, 236, 222),
                       rgba(205, 192, 168), rgba(38, 64, 124), rgba(38, 64, 124)});
            place_row(panel.controls, {40.0f, 180.0f, 90.0f, 120.0f},
                      {{"level", "E.Level", 15.0f},
                       {"feedback", "F.Back", 15.0f},
                       {"time", "D.Time", 15.0f},
                       {"mode", "Mode", 15.0f, ControlKind::Selector}});
            return panel;
        }

        /// @brief Builds the pitch shifter, whose first control steps through the semitones.
        PanelDescriptor pitch_shifter()
        {
            PanelDescriptor panel =
                pedal(SushiDSP::pitch_shifter_descriptor().id,
                      {rgba(150, 34, 38), rgba(150, 34, 38), rgba(188, 48, 50), rgba(126, 26, 30),
                       rgba(250, 240, 232), rgba(250, 240, 232)});
            place_row(
                panel.controls, {58.0f, 162.0f, 52.0f, 85.0f},
                {{"interval", "Interval", 21.0f, ControlKind::Selector}, {"fine", "Fine", 21.0f}});
            place_row(panel.controls, {58.0f, 162.0f, 121.0f, 154.0f},
                      {{"mix", "Mix", 21.0f}, {"level", "Level", 21.0f}});
            return panel;
        }

        /// @brief Builds the noise gate: what it listens for above, how it moves below.
        PanelDescriptor noise_gate()
        {
            PanelDescriptor panel =
                pedal(SushiDSP::noise_gate_descriptor().id,
                      {rgba(62, 66, 72), rgba(62, 66, 72), rgba(92, 98, 106), rgba(48, 52, 58),
                       rgba(236, 238, 240), rgba(236, 238, 240)});
            place_row(panel.controls, {46.0f, 174.0f, 64.0f, 93.0f},
                      {{"threshold", "Thresh", 17.0f},
                       {"hysteresis", "Hyst", 17.0f},
                       {"range", "Range", 17.0f}});
            place_row(panel.controls, {46.0f, 174.0f, 128.0f, 157.0f},
                      {{"attack", "Attack", 17.0f},
                       {"hold", "Hold", 17.0f},
                       {"release", "Release", 17.0f}});
            return panel;
        }

        /// @brief Starts a rack unit of two units' height.
        PanelDescriptor rack(const char* id, const PanelSkin& skin)
        {
            return {id, PanelShape::Rack, K_RACK_SIZE, 0.0f, skin, {}};
        }

        /// @brief Builds the program equalizer: boosts and cuts above, the frequencies and the
        /// bandwidth between and under them, then the high cut's frequency and the output.
        PanelDescriptor program_eq()
        {
            PanelDescriptor panel =
                rack(SushiDSP::program_eq_descriptor().id,
                     {rgba(38, 66, 84), rgba(38, 66, 84), rgba(58, 94, 116), rgba(38, 66, 84),
                      rgba(238, 232, 216), rgba(238, 232, 216)});
            place_row(panel.controls, {140.0f, 280.0f, 88.0f, 146.0f},
                      {{"low_boost", "Low Boost", 30.0f}, {"low_cut", "Low Atten", 30.0f}});
            place_row(panel.controls, {480.0f, 760.0f, 88.0f, 146.0f},
                      {{"high_boost", "High Boost", 30.0f},
                       {"high_cut", "High Atten", 30.0f},
                       {"high_cut_frequency", "Atten Sel", 30.0f, ControlKind::Selector}});
            place_row(panel.controls, {210.0f, 550.0f, 204.0f, 252.0f},
                      {{"low_frequency", "Low Freq", 24.0f, ControlKind::Selector},
                       {"bandwidth", "Bandwidth", 24.0f},
                       {"high_frequency", "High Freq", 24.0f, ControlKind::Selector}});
            place_row(panel.controls, {890.0f, 890.0f, 140.0f, 192.0f},
                      {{"output", "Output", 26.0f}});
            return panel;
        }

        /// @brief Builds the limiter: the two large level knobs, the attack over the release, then
        /// the ratio buttons, the highest at the top.
        PanelDescriptor fet_limiter()
        {
            PanelDescriptor panel =
                rack(SushiDSP::fet_limiter_descriptor().id,
                     {rgba(28, 28, 30), rgba(28, 28, 30), rgba(52, 52, 56), rgba(30, 30, 32),
                      rgba(228, 226, 220), rgba(233, 192, 106)});
            place_row(panel.controls, {190.0f, 410.0f, 132.0f, 208.0f},
                      {{"input", "Input", 48.0f}, {"output", "Output", 48.0f}});
            place_row(panel.controls, {590.0f, 590.0f, 78.0f, 122.0f},
                      {{"attack", "Attack", 22.0f}});
            place_row(panel.controls, {590.0f, 590.0f, 186.0f, 230.0f},
                      {{"release", "Release", 22.0f}});
            panel.marks.push_back({MarkKind::Word, {744.0f, 36.0f, 0.0f, 0.0f}, "Ratio"});
            constexpr const char* K_RATIOS[] = {"4", "8", "12", "20"};
            for (int step = 0; step < 4; ++step)
            {
                const float y = 204.0f - 46.0f * static_cast<float>(step);
                ControlPlacement button{"ratio", ControlKind::Button, {744.0f, y}, 28.0f, ""};
                button.step = static_cast<float>(step);
                panel.controls.push_back(button);
                panel.marks.push_back({MarkKind::Word, {778.0f, y, 0.0f, 0.0f}, K_RATIOS[step]});
            }
            return panel;
        }
    } // namespace

    std::vector<PanelDescriptor> effect_panels()
    {
        return {tube_dreamer(), dt3(), pitch_shifter(), noise_gate(), program_eq(), fet_limiter()};
    }
} // namespace ui
