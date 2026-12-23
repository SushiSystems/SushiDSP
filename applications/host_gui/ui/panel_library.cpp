/**************************************************************************/
/* panel_library.cpp                                                      */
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
 * @file panel_library.cpp
 * @brief Implements the table of product panels and the panel built from a node's parameters.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/panel_library.hpp"

#include <algorithm>
#include <cstddef>
#include <initializer_list>

#include <SushiDSP/nodes/amp5051/amp5051.hpp>
#include <SushiDSP/nodes/dt3/dt3_delay.hpp>
#include <SushiDSP/nodes/fet_limiter/fet_limiter.hpp>
#include <SushiDSP/nodes/hv4/hv4.hpp>
#include <SushiDSP/nodes/jmc80/jmc80.hpp>
#include <SushiDSP/nodes/mark2k/mark2k.hpp>
#include <SushiDSP/nodes/program_eq/program_eq.hpp>
#include <SushiDSP/nodes/tubedreamer/tube_dreamer.hpp>

namespace ui
{
    namespace
    {
        /// @brief Holds the size of an amplifier head's front.
        constexpr Vec2 K_HEAD_SIZE{1000.0f, 430.0f};

        /// @brief Holds the size of a pedal's front.
        constexpr Vec2 K_PEDAL_SIZE{220.0f, 360.0f};

        /// @brief Holds the size of a rack unit's front.
        constexpr Vec2 K_RACK_SIZE{1000.0f, 280.0f};

        /// @brief Holds the height a rack unit gives one row of controls.
        constexpr float K_RACK_ROW = 130.0f;

        /// @brief Counts the controls in one row of a rack unit.
        constexpr std::size_t K_RACK_COLUMNS = 10;

        /// @brief Counts the most parameters a pedal shows.
        constexpr std::size_t K_PEDAL_CONTROLS = 6;

        /// @brief Names one control of a row.
        struct RowControl
        {
                const char* param_id; ///< Holds the parameter.
                const char* caption;  ///< Holds the word under it.
                float size;           ///< Holds its size, as its kind reads it.
        };

        /// @brief Holds a row's place: equal steps between two ends, one height, one caption line.
        struct Row
        {
                float from;      ///< Holds the first control's centre.
                float to;        ///< Holds the last control's centre.
                float y;         ///< Holds every control's centre.
                float caption_y; ///< Holds every caption's height.
        };

        /// @brief Places controls of one kind at equal steps along a row.
        void place_row(std::vector<ControlPlacement>& controls, ControlKind kind, const Row& row,
                       std::initializer_list<RowControl> entries)
        {
            const float steps = static_cast<float>(std::max<std::size_t>(entries.size(), 2) - 1);
            float x = row.from;
            for (const RowControl& entry : entries)
            {
                controls.push_back({entry.param_id, kind, {x, row.y}, entry.size, entry.caption,
                                    row.caption_y});
                x += (row.to - row.from) / steps;
            }
        }

        /// @brief Builds a head whose controls stand in one row.
        PanelDescriptor head(const char* id, const PanelSkin& skin,
                             std::initializer_list<RowControl> controls)
        {
            PanelDescriptor panel{id, PanelShape::Head, K_HEAD_SIZE, 272.0f, skin, {}};
            place_row(panel.controls, ControlKind::Knob, {186.0f, 906.0f, 336.0f, 398.0f},
                      controls);
            return panel;
        }

        /// @brief Builds the Mark IIK: two rows of knobs, the switches, then the equalizer.
        PanelDescriptor mark2k()
        {
            const PanelSkin skin{rgba(96, 54, 32),  rgba(178, 142, 90),  rgba(30, 25, 22),
                                 rgba(14, 11, 10), rgba(234, 223, 201), rgba(46, 26, 14)};
            PanelDescriptor panel{
                SushiDSP::mark2k_descriptor().id, PanelShape::Head, K_HEAD_SIZE, 232.0f, skin, {}};
            place_row(panel.controls, ControlKind::Knob, {168.0f, 548.0f, 278.0f, 318.0f},
                      {{"input_trim", "Trim", 18.0f},
                       {"volume_1", "Volume 1", 23.0f},
                       {"treble", "Treble", 23.0f},
                       {"bass", "Bass", 23.0f},
                       {"middle", "Middle", 23.0f}});
            place_row(panel.controls, ControlKind::Knob, {168.0f, 548.0f, 366.0f, 406.0f},
                      {{"output", "Output", 18.0f},
                       {"lead_drive", "Lead Drive", 23.0f},
                       {"lead_master", "Lead Master", 23.0f},
                       {"master_1", "Master 1", 23.0f},
                       {"presence", "Presence", 23.0f}});
            panel.controls.push_back(
                {"bright", ControlKind::Rocker, {632.0f, 266.0f}, 32.0f, "Bright", 292.0f});
            panel.controls.push_back(
                {"deep", ControlKind::Rocker, {632.0f, 322.0f}, 32.0f, "Deep", 348.0f});
            panel.controls.push_back(
                {"eq_mode", ControlKind::Selector, {632.0f, 380.0f}, 14.0f, "EQ", 406.0f});
            place_row(panel.controls, ControlKind::Fader, {704.0f, 928.0f, 320.0f, 406.0f},
                      {{"eq_80", "80", 130.0f},
                       {"eq_240", "240", 130.0f},
                       {"eq_750", "750", 130.0f},
                       {"eq_2200", "2200", 130.0f},
                       {"eq_6600", "6600", 130.0f}});
            return panel;
        }

        /// @brief Builds a pedal whose controls stand two by two.
        PanelDescriptor pedal(const char* id, const PanelSkin& skin,
                              std::initializer_list<RowControl> upper,
                              std::initializer_list<RowControl> lower)
        {
            PanelDescriptor panel{id, PanelShape::Pedal, K_PEDAL_SIZE, 0.0f, skin, {}};
            place_row(panel.controls, ControlKind::Knob, {58.0f, 162.0f, 52.0f, 85.0f}, upper);
            place_row(panel.controls, ControlKind::Knob, {58.0f, 162.0f, 121.0f, 154.0f}, lower);
            return panel;
        }

        /// @brief Builds the DT-3, whose fourth control chooses the delay range.
        PanelDescriptor dt3()
        {
            const PanelSkin skin{rgba(228, 218, 199), rgba(228, 218, 199), rgba(243, 236, 222),
                                 rgba(205, 192, 168), rgba(38, 64, 124),   rgba(38, 64, 124)};
            PanelDescriptor panel =
                pedal(SushiDSP::dt3_descriptor().id, skin,
                      {{"level", "E.Level", 21.0f}, {"feedback", "F.Back", 21.0f}},
                      {{"time", "D.Time", 21.0f}, {"mode", "Mode", 21.0f}});
            panel.controls.back().kind = ControlKind::Selector;
            return panel;
        }

        /// @brief Starts a rack unit of two units' height.
        PanelDescriptor rack(const char* id, const PanelSkin& skin)
        {
            return {id, PanelShape::Rack, K_RACK_SIZE, 0.0f, skin, {}};
        }

        /// @brief Builds the program equalizer: the lows, the highs, then the output.
        PanelDescriptor program_eq()
        {
            PanelDescriptor panel =
                rack(SushiDSP::program_eq_descriptor().id,
                     {rgba(38, 66, 84), rgba(38, 66, 84), rgba(58, 94, 116), rgba(38, 66, 84),
                      rgba(238, 232, 216), rgba(238, 232, 216)});
            place_row(panel.controls, ControlKind::Knob, {140.0f, 290.0f, 92.0f, 150.0f},
                      {{"low_boost", "Low Boost", 30.0f}, {"low_cut", "Low Cut", 30.0f}});
            place_row(panel.controls, ControlKind::Selector, {215.0f, 215.0f, 206.0f, 246.0f},
                      {{"low_frequency", "Low Freq", 20.0f}});
            place_row(panel.controls, ControlKind::Knob, {430.0f, 730.0f, 92.0f, 150.0f},
                      {{"high_boost", "High Boost", 30.0f},
                       {"bandwidth", "Bandwidth", 30.0f},
                       {"high_cut", "High Cut", 30.0f}});
            place_row(panel.controls, ControlKind::Selector, {505.0f, 730.0f, 206.0f, 246.0f},
                      {{"high_frequency", "High Freq", 20.0f},
                       {"high_cut_frequency", "Cut Freq", 20.0f}});
            place_row(panel.controls, ControlKind::Knob, {880.0f, 880.0f, 130.0f, 188.0f},
                      {{"output", "Output", 30.0f}});
            return panel;
        }

        /// @brief Builds the limiter: how hard it works, how fast, how much, then the output.
        PanelDescriptor fet_limiter()
        {
            PanelDescriptor panel =
                rack(SushiDSP::fet_limiter_descriptor().id,
                     {rgba(28, 28, 30), rgba(28, 28, 30), rgba(52, 52, 56), rgba(30, 30, 32),
                      rgba(228, 226, 220), rgba(233, 192, 106)});
            place_row(panel.controls, ControlKind::Knob, {190.0f, 340.0f, 126.0f, 194.0f},
                      {{"input", "Input", 42.0f}});
            place_row(panel.controls, ControlKind::Knob, {400.0f, 520.0f, 126.0f, 178.0f},
                      {{"attack", "Attack", 26.0f}, {"release", "Release", 26.0f}});
            place_row(panel.controls, ControlKind::Selector, {640.0f, 640.0f, 126.0f, 178.0f},
                      {{"ratio", "Ratio", 26.0f}});
            place_row(panel.controls, ControlKind::Knob, {830.0f, 830.0f, 126.0f, 194.0f},
                      {{"output", "Output", 42.0f}});
            return panel;
        }

        /// @brief Returns the kind of control a parameter gets on a panel built for it.
        ControlKind control_for(SushiDSP::ParamKind kind)
        {
            switch (kind)
            {
            case SushiDSP::ParamKind::Boolean:
                return ControlKind::Rocker;
            case SushiDSP::ParamKind::Choice:
                return ControlKind::Selector;
            default:
                return ControlKind::Knob;
            }
        }
    } // namespace

    const std::vector<PanelDescriptor>& panel_table()
    {
        static const std::vector<PanelDescriptor> K_TABLE{
            head(SushiDSP::jmc80_descriptor().id,
                 {rgba(28, 21, 20), rgba(46, 39, 36), rgba(233, 192, 106), rgba(185, 135, 48),
                  rgba(36, 23, 8), rgba(243, 234, 219)},
                 {{"input_trim", "Trim", 22.0f},
                  {"presence", "Presence", 30.0f},
                  {"bass", "Bass", 30.0f},
                  {"middle", "Middle", 30.0f},
                  {"treble", "Treble", 30.0f},
                  {"master", "Master", 30.0f},
                  {"preamp", "Pre Amp", 30.0f},
                  {"output", "Output", 22.0f}}),
            head(SushiDSP::amp5051_descriptor().id,
                 {rgba(24, 25, 27), rgba(36, 38, 42), rgba(78, 83, 90), rgba(43, 46, 50),
                  rgba(240, 240, 238), rgba(222, 226, 230)},
                 {{"input_trim", "Trim", 22.0f},
                  {"pre_gain", "Pre Gain", 28.0f},
                  {"low", "Low", 28.0f},
                  {"mid", "Mid", 28.0f},
                  {"high", "High", 28.0f},
                  {"post_gain", "Post Gain", 28.0f},
                  {"resonance", "Resonance", 28.0f},
                  {"presence", "Presence", 28.0f},
                  {"output", "Output", 22.0f}}),
            mark2k(),
            head(SushiDSP::hv4_descriptor().id,
                 {rgba(30, 41, 68), rgba(24, 32, 52), rgba(205, 210, 218), rgba(143, 151, 163),
                  rgba(20, 26, 40), rgba(214, 222, 238)},
                 {{"input_trim", "Trim", 20.0f},
                  {"gain", "Gain", 26.0f},
                  {"bass", "Bass", 26.0f},
                  {"middle", "Middle", 26.0f},
                  {"treble", "Treble", 26.0f},
                  {"volume", "Volume", 26.0f},
                  {"deep", "Deep", 26.0f},
                  {"presence", "Presence", 26.0f},
                  {"master", "Master", 26.0f},
                  {"output", "Output", 20.0f}}),
            pedal(SushiDSP::tube_dreamer_descriptor().id,
                  {rgba(88, 130, 60), rgba(88, 130, 60), rgba(118, 160, 84), rgba(72, 108, 48),
                   rgba(250, 247, 232), rgba(250, 247, 232)},
                  {{"drive", "Drive", 21.0f}, {"tone", "Tone", 21.0f}},
                  {{"level", "Level", 21.0f}, {"input_trim", "Trim", 21.0f}}),
            dt3(),
            program_eq(),
            fet_limiter()};
        return K_TABLE;
    }

    const PanelDescriptor* panel_for(const std::string& descriptor_id)
    {
        for (const PanelDescriptor& panel : panel_table())
        {
            if (descriptor_id == panel.descriptor_id)
            {
                return &panel;
            }
        }
        return nullptr;
    }

    PanelDescriptor auto_panel(const SushiDSP::NodeDescriptor& node)
    {
        const std::size_t count = node.parameter_count;
        const bool is_pedal = count <= K_PEDAL_CONTROLS;
        const std::size_t columns = !is_pedal ? K_RACK_COLUMNS : count <= 4 ? 2 : 3;
        const std::size_t rows = std::max<std::size_t>(1, (count + columns - 1) / columns);
        PanelDescriptor panel;
        panel.descriptor_id = node.id;
        panel.shape = is_pedal ? PanelShape::Pedal : PanelShape::Rack;
        panel.size = is_pedal ? K_PEDAL_SIZE
                              : Vec2{K_HEAD_SIZE.x, K_RACK_ROW * static_cast<float>(rows) + 20.0f};
        panel.skin = {rgba(70, 66, 64), rgba(70, 66, 64), rgba(104, 98, 94), rgba(58, 54, 52),
                      rgba(243, 234, 219), rgba(243, 234, 219)};
        const float step = (is_pedal ? 188.0f : 860.0f) / static_cast<float>(columns);
        const float left = is_pedal ? 16.0f : 110.0f;
        const float radius = !is_pedal ? 26.0f : columns == 2 ? 21.0f : 17.0f;
        for (std::size_t index = 0; index < count; ++index)
        {
            const SushiDSP::ParameterDescriptor& param = node.parameters[index];
            const ControlKind kind = control_for(param.kind);
            const float x = left + step * (static_cast<float>(index % columns) + 0.5f);
            const float row = static_cast<float>(index / columns);
            const float y = is_pedal ? 52.0f + 69.0f * row : 62.0f + K_RACK_ROW * row;
            const float below = is_pedal ? 33.0f : 52.0f;
            panel.controls.push_back({param.id, kind, {x, y},
                                      kind == ControlKind::Rocker ? 1.6f * radius : radius,
                                      param.label, y + below});
        }
        return panel;
    }
} // namespace ui
