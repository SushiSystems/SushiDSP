/**************************************************************************/
/* amplifier_panels.cpp                                                   */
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
 * @file amplifier_panels.cpp
 * @brief Lays out the front panel of every amplifier head.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/amplifier_panels.hpp"

#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

#include <SushiDSP/nodes/amp5051/amp5051.hpp>
#include <SushiDSP/nodes/hv4/hv4.hpp>
#include <SushiDSP/nodes/jmc80/jmc80.hpp>
#include <SushiDSP/nodes/jmc90/jmc90.hpp>
#include <SushiDSP/nodes/mark2k/mark2k.hpp>
#include <SushiDSP/nodes/mark5k/mark5k.hpp>
#include <SushiDSP/nodes/rektifier/rektifier.hpp>
#include <SushiDSP/nodes/triple_krown/triple_krown.hpp>

#include "ui/head_front.hpp"
#include "ui/head_rear.hpp"

namespace ui
{
    namespace
    {
        /// @brief Returns a knob.
        ControlPlacement knob_at(const char* id, const char* caption, Vec2 centre, float radius)
        {
            return {id, ControlKind::Knob, centre, radius, caption};
        }

        /// @brief Returns a lever with the words of its positions beside it.
        ControlPlacement lever_at(const char* id, const char* caption, Vec2 centre, float length,
                                  StepWay way, std::vector<const char*> legend)
        {
            ControlPlacement lever{id, ControlKind::Toggle, centre, length, caption};
            lever.way = way;
            lever.legend = std::move(legend);
            return lever;
        }

        /// @brief Returns a button, a jack or a lamp that puts a switch on one step.
        ControlPlacement step_at(const char* id, ControlKind kind, Vec2 centre, float size,
                                 float step)
        {
            ControlPlacement control{id, kind, centre, size, ""};
            control.step = step;
            return control;
        }

        /// @brief Returns a front with a rear that holds the trim and the level alone.
        HeadPanels with_rear(const HeadFront& front)
        {
            return {front.panel(), HeadRear(front.panel()).finish()};
        }

        /// @brief Places one row of knobs at equal steps.
        void place_knobs(HeadFront& head, Vec2 first, float step, float radius,
                         const std::vector<std::pair<const char*, const char*>>& knobs)
        {
            float x = first.x;
            for (const std::pair<const char*, const char*>& knob : knobs)
            {
                head.place(knob_at(knob.first, knob.second, {x, first.y}, radius));
                x += step;
            }
        }

        /// @brief Places the five faders of a graphic equalizer in their frame.
        void place_equalizer(HeadFront& head, const Rect& frame, const char* word)
        {
            constexpr std::pair<const char*, const char*> K_BANDS[] = {{"eq_80", "80"},
                                                                       {"eq_240", "240"},
                                                                       {"eq_750", "750"},
                                                                       {"eq_2200", "2200"},
                                                                       {"eq_6600", "6600"}};
            head.mark(MarkKind::Frame, frame, word);
            const float top = word[0] == '\0' ? 10.0f : 24.0f;
            const float height = frame.h - top - 26.0f;
            const float step = (frame.w - 48.0f) / 4.0f;
            float x = frame.x + 24.0f;
            for (const std::pair<const char*, const char*>& band : K_BANDS)
            {
                head.place({band.first,
                            ControlKind::Fader,
                            {x, frame.y + top + 0.5f * height},
                            height,
                            band.second});
                x += step;
            }
        }

        /// @brief Names the six knobs a channel of three amplifiers has.
        struct ChannelKnobs
        {
                const char* gain;     ///< Holds the gain's parameter.
                const char* treble;   ///< Holds the treble's.
                const char* middle;   ///< Holds the middle's.
                const char* bass;     ///< Holds the bass's.
                const char* presence; ///< Holds the presence's.
                const char* master;   ///< Holds the master's.
        };

        /// @brief Holds the knobs of channels 1, 2 and 3 of those amplifiers.
        constexpr ChannelKnobs K_CHANNELS[] = {
            {"ch1_gain", "ch1_treble", "ch1_middle", "ch1_bass", "ch1_presence", "ch1_master"},
            {"ch2_gain", "ch2_treble", "ch2_middle", "ch2_bass", "ch2_presence", "ch2_master"},
            {"ch3_gain", "ch3_treble", "ch3_middle", "ch3_bass", "ch3_presence", "ch3_master"}};

        /// @brief Builds the JMC 80: one row, the two input jacks at its right end.
        HeadPanels jmc80()
        {
            HeadFront head(SushiDSP::jmc80_descriptor().id,
                           {rgba(24, 24, 26), rgba(42, 42, 45), rgba(222, 186, 102),
                            rgba(176, 134, 52), rgba(22, 22, 24), rgba(242, 242, 242)},
                           150.0f, 19.0f);
            head.place_power(ControlKind::Rocker, {92.0f, 68.0f}, 78.0f);
            place_knobs(head, {336.0f, 68.0f}, 84.0f, 29.0f,
                        {{"presence", "Presence"},
                         {"bass", "Bass"},
                         {"middle", "Middle"},
                         {"treble", "Treble"},
                         {"master", "Master"},
                         {"preamp", "Pre Amp"}});
            head.place(step_at("input", ControlKind::Jack, {852.0f, 46.0f}, 18.0f, 0.0f));
            head.place(step_at("input", ControlKind::Jack, {852.0f, 108.0f}, 18.0f, 1.0f));
            head.write({896.0f, 46.0f}, "High");
            head.write({896.0f, 108.0f}, "Low");
            return with_rear(head);
        }

        /// @brief Builds the JMC 90: from the right the two drives, the tone, then the masters. The
        /// places of the two reverb knobs stay empty.
        HeadPanels jmc90()
        {
            HeadFront head(SushiDSP::jmc90_descriptor().id,
                           {rgba(22, 22, 24), rgba(38, 38, 41), rgba(218, 184, 106),
                            rgba(170, 132, 56), rgba(22, 22, 24), rgba(242, 242, 242)},
                           140.0f, 16.0f);
            constexpr float K_Y = 64.0f, K_RADIUS = 23.0f, K_STEP = 66.0f;
            head.place_power(ControlKind::Rocker, {92.0f, K_Y}, 66.0f);
            ControlPlacement channel =
                step_at("channel", ControlKind::Button, {184.0f, K_Y}, 32.0f, 1.0f);
            channel.caption = "Ch. B";
            channel.caption_y = 105.0f;
            head.place(std::move(channel));
            head.place(knob_at("master_b", "Master B", {252.0f, K_Y}, K_RADIUS));
            head.place(knob_at("master_a", "Master A", {384.0f, K_Y}, K_RADIUS));
            place_knobs(head, {516.0f, K_Y}, K_STEP, K_RADIUS,
                        {{"presence", "Presence"},
                         {"bass", "Bass"},
                         {"middle", "Middle"},
                         {"treble", "Treble"},
                         {"gain", "Lead Gain"},
                         {"preamp_volume", "Preamp"}});
            HeadRear rear(head.panel());
            rear.place(lever_at("power", "Power", {}, 52.0f, StepWay::Down, {"High", "Low"}),
                       500.0f);
            return {head.panel(), rear.finish()};
        }

        /// @brief Builds the 5051: each channel's drive, the shared tone, then the two outputs.
        HeadPanels amp5051()
        {
            HeadFront head(SushiDSP::amp5051_descriptor().id,
                           {rgba(24, 25, 27), rgba(36, 38, 42), rgba(78, 83, 90), rgba(43, 46, 50),
                            rgba(240, 240, 240), rgba(230, 232, 236)},
                           150.0f, 15.0f);
            constexpr float K_Y = 80.0f, K_RADIUS = 23.0f, K_HIGH = 144.0f;
            ControlPlacement channel =
                step_at("channel", ControlKind::Button, {72.0f, K_Y}, 28.0f, 1.0f);
            channel.caption = "Channel";
            channel.caption_y = 120.0f;
            head.place(std::move(channel));

            head.mark(MarkKind::Frame, {100.0f, 3.0f, 128.0f, K_HIGH}, "Rhythm");
            head.place(step_at("channel", ControlKind::Lamp, {114.0f, K_Y}, 6.0f, 0.0f));
            head.place(knob_at("rhythm_pre_gain", "Pre Gain", {160.0f, K_Y}, K_RADIUS));
            ControlPlacement bright =
                step_at("bright", ControlKind::Button, {208.0f, 62.0f}, 16.0f, 1.0f);
            bright.caption = "Bright";
            bright.caption_y = 43.0f;
            head.place(std::move(bright));
            ControlPlacement crunch =
                step_at("crunch", ControlKind::Button, {208.0f, 101.0f}, 16.0f, 1.0f);
            crunch.caption = "Crunch";
            head.place(std::move(crunch));

            head.mark(MarkKind::Frame, {232.0f, 3.0f, 94.0f, K_HIGH}, "Lead");
            head.place(step_at("channel", ControlKind::Lamp, {246.0f, K_Y}, 6.0f, 1.0f));
            head.place(knob_at("pre_gain", "Pre Gain", {288.0f, K_Y}, K_RADIUS));

            head.mark(MarkKind::Frame, {330.0f, 3.0f, 206.0f, K_HIGH}, "Equalization");
            place_knobs(head, {364.0f, K_Y}, 69.0f, K_RADIUS,
                        {{"low", "Low"}, {"mid", "Mid"}, {"high", "High"}});
            head.mark(MarkKind::Frame, {540.0f, 3.0f, 72.0f, K_HIGH}, "Rhythm");
            head.place(knob_at("rhythm_post_gain", "Post Gain", {576.0f, K_Y}, K_RADIUS));
            head.mark(MarkKind::Frame, {616.0f, 3.0f, 72.0f, K_HIGH}, "Lead");
            head.place(knob_at("post_gain", "Post Gain", {652.0f, K_Y}, K_RADIUS));
            head.mark(MarkKind::Frame, {692.0f, 3.0f, 142.0f, K_HIGH}, "Power Amp");
            place_knobs(head, {728.0f, K_Y}, 70.0f, K_RADIUS,
                        {{"resonance", "Resonance"}, {"presence", "Presence"}});
            head.place_power(ControlKind::Rocker, {900.0f, K_Y}, 64.0f);
            return with_rear(head);
        }

        /// @brief Builds the Mark IIK: one row of knobs with their pulls over them, the equalizer,
        /// then the switches.
        HeadPanels mark2k()
        {
            HeadFront head(SushiDSP::mark2k_descriptor().id,
                           {rgba(96, 56, 34), rgba(176, 144, 96), rgba(26, 26, 28),
                            rgba(14, 14, 16), rgba(240, 240, 240), rgba(46, 28, 18)},
                           160.0f, 14.0f);
            constexpr float K_FIRST = 86.0f, K_STEP = 74.0f;
            place_knobs(head, {K_FIRST, 90.0f}, K_STEP, 25.0f,
                        {{"volume_1", "Volume 1"},
                         {"treble", "Treble"},
                         {"bass", "Bass"},
                         {"middle", "Middle"},
                         {"master_1", "Master 1"},
                         {"lead_drive", "Lead Drive"},
                         {"lead_master", "Lead Master"}});
            const auto pull = [&head](const char* id, const char* caption, int knob)
            {
                ControlPlacement collar =
                    step_at(id, ControlKind::Pull,
                            {K_FIRST + K_STEP * static_cast<float>(knob), 20.0f}, 20.0f, 1.0f);
                collar.caption = caption;
                head.place(std::move(collar));
            };
            pull("bright", "Pull Bright", 0);
            pull("treble_shift", "Pull Shift", 1);
            pull("bass_shift", "Pull Shift", 2);
            pull("deep", "Pull Deep", 4);
            pull("channel", "Pull Lead", 5);
            pull("lead_bright", "Pull Bright", 6);
            place_equalizer(head, {576.0f, 4.0f, 208.0f, 152.0f}, "");
            head.place(lever_at("eq_mode", "EQ", {822.0f, 68.0f}, 60.0f, StepWay::Up,
                                {"Out", "In", "Auto"}));
            head.place_power(ControlKind::Toggle, {910.0f, 68.0f}, 60.0f);
            HeadRear rear(head.panel());
            rear.place(knob_at("presence", "Presence", {}, 30.0f), 380.0f);
            rear.place(lever_at("power", "Class", {}, 52.0f, StepWay::Down, {"75 W", "15 W"}),
                       620.0f);
            return {head.panel(), rear.finish()};
        }

        /// @brief Places a lamp that lights with a channel and calls it up.
        void place_lamp(HeadFront& head, Vec2 centre, float channel)
        {
            head.place(step_at("channel", ControlKind::Lamp, centre, 6.0f, channel));
        }

        /// @brief Names the switches one channel of the Mark VK has.
        struct Mark5kSwitches
        {
                const char* mode;               ///< Holds the mode's parameter.
                std::vector<const char*> modes; ///< Holds the words of the modes.
                const char* equalizer;          ///< Holds the equalizer switch's parameter.
                const char* power;              ///< Holds the wattage's parameter.
        };

        /// @brief Builds the Mark VK: a frame for each channel, the equalizer, then the power.
        HeadPanels mark5k()
        {
            HeadFront head(SushiDSP::mark5k_descriptor().id,
                           {rgba(20, 20, 22), rgba(34, 34, 36), rgba(40, 40, 42), rgba(18, 18, 20),
                            rgba(238, 238, 240), rgba(238, 238, 240)},
                           230.0f, 13.0f);
            const Mark5kSwitches switches[] = {
                {"ch1_mode", {"Clean", "Fat", "Tweed"}, "ch1_equalizer", "ch1_power"},
                {"ch2_mode", {"Edge", "Crunch", "IK"}, "ch2_equalizer", "ch2_power"},
                {"ch3_mode", {"IIK", "IVK", "Extr."}, "ch3_equalizer", "ch3_power"}};
            constexpr float K_WIDTH = 202.0f, K_COLUMN = 48.0f, K_RADIUS = 17.0f;
            for (int channel = 0; channel < 3; ++channel)
            {
                const float x = 46.0f + 208.0f * static_cast<float>(channel);
                const ChannelKnobs& knobs = K_CHANNELS[channel];
                const Mark5kSwitches& own = switches[channel];
                head.mark(MarkKind::Frame, {x, 4.0f, K_WIDTH, 222.0f},
                          "Channel " + std::to_string(channel + 1));
                place_lamp(head, {x + 142.0f, 14.0f}, static_cast<float>(channel));
                head.place(
                    lever_at(own.mode, "", {x + 17.0f, 56.0f}, 44.0f, StepWay::Down, own.modes));
                head.place(lever_at(own.equalizer, "", {x + 17.0f, 122.0f}, 32.0f, StepWay::Up,
                                    {"EQ off", "EQ on"}));
                head.place(lever_at(own.power, "", {x + 17.0f, 186.0f}, 44.0f, StepWay::Down,
                                    {"90 W", "45 W", "10 W"}));
                place_knobs(
                    head, {x + 78.0f, 66.0f}, K_COLUMN, K_RADIUS,
                    {{knobs.gain, "Gain"}, {knobs.master, "Master"}, {knobs.presence, "Pres"}});
                place_knobs(
                    head, {x + 78.0f, 170.0f}, K_COLUMN, K_RADIUS,
                    {{knobs.treble, "Treble"}, {knobs.middle, "Mid"}, {knobs.bass, "Bass"}});
            }
            head.place(lever_at("ch1_bold", "", {148.0f, 124.0f}, 24.0f, StepWay::Down, {}));
            head.write({172.0f, 122.0f}, "Bold");
            head.place(lever_at("ch3_bright", "", {564.0f, 124.0f}, 24.0f, StepWay::Down, {}));
            head.write({590.0f, 122.0f}, "Bright");
            place_equalizer(head, {670.0f, 4.0f, 184.0f, 222.0f}, "Equalizer");
            head.place_power(ControlKind::Toggle, {908.0f, 104.0f}, 60.0f);
            return with_rear(head);
        }

        /// @brief Places the six knobs of a channel in two rows, as three amplifiers have them.
        void place_channel(HeadFront& head, float x, float step, const ChannelKnobs& knobs)
        {
            constexpr float K_RADIUS = 24.0f, K_UPPER = 66.0f, K_LOWER = 176.0f;
            place_knobs(head, {x, K_UPPER}, step, K_RADIUS,
                        {{knobs.presence, "Pres"}, {knobs.master, "Master"}, {knobs.gain, "Gain"}});
            place_knobs(head, {x, K_LOWER}, step, K_RADIUS,
                        {{knobs.bass, "Bass"}, {knobs.middle, "Mid"}, {knobs.treble, "Treble"}});
        }

        /// @brief Builds a Rektifier: channel 3 leftmost, each with its switches at the right.
        HeadPanels rektifier(const char* id, const PanelSkin& skin)
        {
            HeadFront head(id, skin, 240.0f, 15.0f);
            constexpr std::pair<const char*, const char*> K_SWITCHES[] = {
                {"ch1_mode", "ch1_power"}, {"ch2_mode", "ch2_power"}, {"ch3_mode", "ch3_power"}};
            constexpr float K_WIDTH = 276.0f, K_SWITCH_X = 224.0f;
            head.place_power(ControlKind::Toggle, {78.0f, 66.0f}, 60.0f);
            float x = 118.0f;
            for (const int channel : {2, 1, 0})
            {
                head.mark(MarkKind::Frame, {x, 4.0f, K_WIDTH, 232.0f},
                          "Channel " + std::to_string(channel + 1));
                place_channel(head, x + 42.0f, 68.0f, K_CHANNELS[channel]);
                const std::vector<const char*> modes =
                    channel == 0 ? std::vector<const char*>{"Clean", "Pushed"}
                                 : std::vector<const char*>{"Raw", "Vintage", "Modern"};
                head.place(lever_at(K_SWITCHES[channel].first, "", {x + K_SWITCH_X, 62.0f}, 48.0f,
                                    StepWay::Down, modes));
                place_lamp(head, {x + K_SWITCH_X, 120.0f}, static_cast<float>(channel));
                head.place(lever_at(K_SWITCHES[channel].second, "", {x + K_SWITCH_X, 176.0f}, 40.0f,
                                    StepWay::Down, {"Full", "50 W"}));
                x += K_WIDTH + 6.0f;
            }
            const std::vector<const char*> rectifiers{"Diode", "Tube"};
            HeadRear rear(head.panel());
            rear.place(lever_at("ch1_rectifier", "Channel 1", {}, 52.0f, StepWay::Down, rectifiers),
                       260.0f);
            rear.place(lever_at("ch2_rectifier", "Channel 2", {}, 52.0f, StepWay::Down, rectifiers),
                       390.0f);
            rear.place(lever_at("ch3_rectifier", "Channel 3", {}, 52.0f, StepWay::Down, rectifiers),
                       520.0f);
            rear.place(
                lever_at("power", "Main Power", {}, 48.0f, StepWay::Left, {"Bold", "Spongy"}),
                700.0f);
            return {head.panel(), rear.finish()};
        }

        /// @brief Builds the Triple Krown: the power and the output, the high channel, the low
        /// one and the clean one, then the channel switch.
        HeadPanels triple_krown()
        {
            HeadFront head(SushiDSP::triple_krown_descriptor().id,
                           {rgba(24, 24, 26), rgba(40, 40, 43), rgba(208, 208, 212),
                            rgba(152, 152, 158), rgba(22, 22, 24), rgba(240, 240, 242)},
                           240.0f, 15.0f);
            constexpr float K_WIDTH = 224.0f;
            constexpr const char* K_NAMES[] = {"Clean", "Lo", "Hi"};
            constexpr std::pair<const char*, const char*> K_VOICES[] = {
                {"ch1_drive", "Drive"}, {"ch2_tight", "Tight"}, {"ch3_tight", "Tight"}};
            head.place_power(ControlKind::Toggle, {66.0f, 66.0f}, 60.0f);
            head.place(knob_at("amp_output", "Output", {126.0f, 176.0f}, 24.0f));
            float x = 166.0f;
            for (const int channel : {2, 1, 0})
            {
                head.mark(MarkKind::Frame, {x, 4.0f, K_WIDTH, 232.0f}, K_NAMES[channel]);
                place_channel(head, x + 42.0f, 70.0f, K_CHANNELS[channel]);
                head.place(lever_at(K_VOICES[channel].first, "", {x + 77.0f, 144.0f}, 24.0f,
                                    StepWay::Up, {}));
                head.write({x + 77.0f, 123.0f}, K_VOICES[channel].second);
                place_lamp(head, {x + 212.0f, 120.0f}, static_cast<float>(channel));
                x += K_WIDTH + 6.0f;
            }
            head.place(lever_at("channel", "Channel", {905.0f, 66.0f}, 40.0f, StepWay::Left,
                                {"Clean", "Lo", "Hi"}));
            return with_rear(head);
        }

        /// @brief Builds the HV-4: a slanted field with a column for each channel and a row for
        /// each control, then the shared controls on one more slant. The places of the second
        /// master, the standby switch, the second input and the script buttons stay empty.
        HeadPanels hv4()
        {
            HeadFront head(SushiDSP::hv4_descriptor().id,
                           {rgba(30, 41, 68), rgba(24, 32, 52), rgba(205, 210, 218),
                            rgba(143, 151, 163), rgba(20, 26, 40), rgba(214, 222, 238)},
                           262.0f, 14.0f);
            constexpr float K_FIRST_X = 235.0f, K_FIRST_Y = 79.0f, K_RADIUS = 14.0f;
            constexpr float K_COLUMN = 115.0f, K_ROW = 37.0f, K_SLANT = 33.0f;
            constexpr float K_BAR = 16.0f, K_LAMP_Y = 42.0f, K_WORD_Y = 22.0f;
            constexpr int K_ROWS = 5, K_COLUMNS = 4;
            constexpr const char* K_WORDS[K_ROWS] = {"Gain", "Volume", "Treble", "Middle", "Bass"};
            constexpr const char* K_IDS[K_ROWS][K_COLUMNS] = {
                {"ch1_gain", "ch2_gain", "gain", "ch4_gain"},
                {"ch1_volume", "ch2_volume", "volume", "ch4_volume"},
                {"ch1_treble", "ch2_treble", "treble", "ch4_treble"},
                {"ch1_middle", "ch2_middle", "middle", "ch4_middle"},
                {"ch1_bass", "ch2_bass", "bass", "ch4_bass"}};
            for (int column = 0; column < K_COLUMNS; ++column)
            {
                const float x = K_FIRST_X + K_COLUMN * static_cast<float>(column);
                head.place(step_at("channel", ControlKind::Lamp, {x + K_SLANT, K_LAMP_Y}, 8.0f,
                                   static_cast<float>(column)));
                head.write({x + K_SLANT, K_WORD_Y}, "CH " + std::to_string(column + 1));
                for (int row = 0; row < K_ROWS; ++row)
                {
                    const float down = static_cast<float>(row);
                    const Vec2 at{x - K_SLANT * down, K_FIRST_Y + K_ROW * down};
                    if (column + 1 < K_COLUMNS)
                    {
                        head.mark(MarkKind::Bar,
                                  {at.x + K_RADIUS, at.y - 0.5f * K_BAR, K_COLUMN - 2.0f * K_RADIUS,
                                   K_BAR},
                                  K_WORDS[row]);
                    }
                    head.place(knob_at(K_IDS[row][column], "", at, K_RADIUS));
                }
            }
            for (const std::pair<const char*, float>& bright :
                 {std::pair<const char*, float>{"ch1_bright", K_FIRST_X},
                  std::pair<const char*, float>{"ch2_bright", K_FIRST_X + K_COLUMN}})
            {
                const float x = bright.second - K_SLANT;
                head.place(lever_at(bright.first, "", {x, K_LAMP_Y}, 24.0f, StepWay::Up, {}));
                head.write({x + 32.0f, K_LAMP_Y}, "Bright");
            }
            const auto shared = [&head](const char* id, const char* word, Vec2 at)
            {
                constexpr float K_WIDTH = 92.0f;
                head.mark(MarkKind::Arrow,
                          {at.x - K_RADIUS - K_WIDTH, at.y - 0.5f * K_BAR, K_WIDTH, K_BAR}, word);
                head.place(knob_at(id, "", at, K_RADIUS));
            };
            shared("master", "Volume", {782.0f, 78.0f});
            shared("presence", "Presence", {693.0f, 176.0f});
            shared("deep", "Deep", {650.0f, 226.0f});
            head.place_power(ControlKind::Rocker, {907.0f, 78.0f}, 62.0f);
            return with_rear(head);
        }
    } // namespace

    std::vector<HeadPanels> amplifier_panels()
    {
        return {jmc80(),
                amp5051(),
                mark2k(),
                hv4(),
                jmc90(),
                mark5k(),
                rektifier(SushiDSP::dual_rektifier_descriptor().id,
                          {rgba(22, 22, 24), rgba(32, 33, 36), rgba(198, 202, 206),
                           rgba(120, 126, 132), rgba(18, 20, 24), rgba(232, 234, 236)}),
                rektifier(SushiDSP::triple_rektifier_descriptor().id,
                          {rgba(16, 16, 18), rgba(24, 25, 28), rgba(214, 216, 220),
                           rgba(148, 152, 158), rgba(18, 20, 24), rgba(240, 240, 242)}),
                triple_krown()};
    }
} // namespace ui
