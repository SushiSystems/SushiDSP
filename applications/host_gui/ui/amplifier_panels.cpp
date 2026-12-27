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
        PanelDescriptor jmc80()
        {
            HeadFront head(SushiDSP::jmc80_descriptor().id,
                           {rgba(28, 21, 20), rgba(46, 39, 36), rgba(233, 192, 106),
                            rgba(185, 135, 48), rgba(36, 23, 8), rgba(243, 234, 219)},
                           104.0f, 17.0f);
            head.place_power(ControlKind::Rocker, {92.0f, 44.0f}, 58.0f);
            place_knobs(head, {336.0f, 44.0f}, 84.0f, 24.0f,
                        {{"presence", "Presence"},
                         {"bass", "Bass"},
                         {"middle", "Middle"},
                         {"treble", "Treble"},
                         {"master", "Master"},
                         {"preamp", "Pre Amp"}});
            head.place(step_at("input", ControlKind::Jack, {852.0f, 28.0f}, 14.0f, 0.0f));
            head.place(step_at("input", ControlKind::Jack, {852.0f, 72.0f}, 14.0f, 1.0f));
            head.write({890.0f, 28.0f}, "High");
            head.write({890.0f, 72.0f}, "Low");
            return head.finish();
        }

        /// @brief Builds the JMC 90: from the right the two drives, the tone, then the masters. The
        /// places of the two reverb knobs stay empty.
        PanelDescriptor jmc90()
        {
            HeadFront head(SushiDSP::jmc90_descriptor().id,
                           {rgba(26, 24, 24), rgba(40, 38, 38), rgba(226, 190, 112),
                            rgba(176, 134, 58), rgba(34, 24, 10), rgba(243, 236, 222)},
                           104.0f, 15.0f);
            constexpr float K_Y = 44.0f, K_RADIUS = 21.0f, K_STEP = 66.0f;
            head.place_power(ControlKind::Rocker, {92.0f, 44.0f}, 50.0f);
            ControlPlacement channel =
                step_at("channel", ControlKind::Button, {184.0f, K_Y}, 24.0f, 1.0f);
            channel.caption = "Ch. B";
            channel.caption_y = 81.0f;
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
            head.place_rear(lever_at("power", "Power", {}, 28.0f, StepWay::Down, {"High", "Low"}),
                            250.0f);
            return head.finish();
        }

        /// @brief Builds the 5051: each channel's drive, the shared tone, then the two outputs.
        PanelDescriptor amp5051()
        {
            HeadFront head(SushiDSP::amp5051_descriptor().id,
                           {rgba(24, 25, 27), rgba(36, 38, 42), rgba(78, 83, 90), rgba(43, 46, 50),
                            rgba(240, 240, 238), rgba(222, 226, 230)},
                           112.0f, 14.0f);
            constexpr float K_Y = 52.0f, K_RADIUS = 20.0f, K_HIGH = 106.0f;
            ControlPlacement channel =
                step_at("channel", ControlKind::Button, {72.0f, K_Y}, 20.0f, 1.0f);
            channel.caption = "Channel";
            channel.caption_y = 87.0f;
            head.place(std::move(channel));

            head.mark(MarkKind::Frame, {100.0f, 3.0f, 128.0f, K_HIGH}, "Rhythm");
            head.place(step_at("channel", ControlKind::Lamp, {114.0f, K_Y}, 6.0f, 0.0f));
            head.place(knob_at("rhythm_pre_gain", "Pre Gain", {160.0f, K_Y}, K_RADIUS));
            ControlPlacement bright =
                step_at("bright", ControlKind::Button, {207.0f, 40.0f}, 15.0f, 1.0f);
            bright.caption = "Bright";
            bright.caption_y = 23.0f;
            head.place(std::move(bright));
            ControlPlacement crunch =
                step_at("crunch", ControlKind::Button, {207.0f, 70.0f}, 15.0f, 1.0f);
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
            head.place_power(ControlKind::Rocker, {900.0f, K_Y}, 46.0f);
            return head.finish();
        }

        /// @brief Builds the Mark IIK: one row of knobs with their pulls over them, the equalizer,
        /// then the switches.
        PanelDescriptor mark2k()
        {
            HeadFront head(SushiDSP::mark2k_descriptor().id,
                           {rgba(96, 54, 32), rgba(178, 142, 90), rgba(30, 25, 22),
                            rgba(14, 11, 10), rgba(234, 223, 201), rgba(46, 26, 14)},
                           116.0f, 14.0f);
            constexpr float K_FIRST = 86.0f, K_STEP = 74.0f;
            place_knobs(head, {K_FIRST, 60.0f}, K_STEP, 22.0f,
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
                            {K_FIRST + K_STEP * static_cast<float>(knob), 15.0f}, 17.0f, 1.0f);
                collar.caption = caption;
                head.place(std::move(collar));
            };
            pull("bright", "Pull Bright", 0);
            pull("treble_shift", "Pull Shift", 1);
            pull("bass_shift", "Pull Shift", 2);
            pull("deep", "Pull Deep", 4);
            pull("channel", "Pull Lead", 5);
            pull("lead_bright", "Pull Bright", 6);
            place_equalizer(head, {576.0f, 4.0f, 208.0f, 110.0f}, "");
            head.place(lever_at("eq_mode", "EQ", {822.0f, 48.0f}, 44.0f, StepWay::Up,
                                {"Out", "In", "Auto"}));
            head.place_power(ControlKind::Toggle, {910.0f, 48.0f}, 44.0f);
            head.place_rear(knob_at("presence", "Presence", {}, 13.0f), 250.0f);
            head.place_rear(lever_at("power", "Class", {}, 28.0f, StepWay::Down, {"75 W", "15 W"}),
                            340.0f);
            return head.finish();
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
        PanelDescriptor mark5k()
        {
            HeadFront head(SushiDSP::mark5k_descriptor().id,
                           {rgba(20, 20, 22), rgba(34, 34, 36), rgba(40, 40, 42), rgba(18, 18, 20),
                            rgba(232, 232, 230), rgba(236, 232, 224)},
                           174.0f, 13.0f);
            const Mark5kSwitches switches[] = {
                {"ch1_mode", {"Clean", "Fat", "Tweed"}, "ch1_equalizer", "ch1_power"},
                {"ch2_mode", {"Edge", "Crunch", "IK"}, "ch2_equalizer", "ch2_power"},
                {"ch3_mode", {"IIK", "IVK", "Extr."}, "ch3_equalizer", "ch3_power"}};
            constexpr float K_WIDTH = 202.0f, K_COLUMN = 48.0f, K_RADIUS = 16.0f;
            for (int channel = 0; channel < 3; ++channel)
            {
                const float x = 46.0f + 208.0f * static_cast<float>(channel);
                const ChannelKnobs& knobs = K_CHANNELS[channel];
                const Mark5kSwitches& own = switches[channel];
                head.mark(MarkKind::Frame, {x, 4.0f, K_WIDTH, 166.0f},
                          "Channel " + std::to_string(channel + 1));
                place_lamp(head, {x + 142.0f, 14.0f}, static_cast<float>(channel));
                head.place(
                    lever_at(own.mode, "", {x + 17.0f, 46.0f}, 32.0f, StepWay::Down, own.modes));
                head.place(lever_at(own.equalizer, "", {x + 17.0f, 94.0f}, 24.0f, StepWay::Up,
                                    {"EQ off", "EQ on"}));
                head.place(lever_at(own.power, "", {x + 17.0f, 142.0f}, 32.0f, StepWay::Down,
                                    {"90 W", "45 W", "10 W"}));
                place_knobs(
                    head, {x + 78.0f, 50.0f}, K_COLUMN, K_RADIUS,
                    {{knobs.gain, "Gain"}, {knobs.master, "Master"}, {knobs.presence, "Pres"}});
                place_knobs(
                    head, {x + 78.0f, 128.0f}, K_COLUMN, K_RADIUS,
                    {{knobs.treble, "Treble"}, {knobs.middle, "Mid"}, {knobs.bass, "Bass"}});
            }
            head.place(lever_at("ch1_bold", "", {148.0f, 98.0f}, 20.0f, StepWay::Down, {}));
            head.write({172.0f, 95.0f}, "Bold");
            head.place(lever_at("ch3_bright", "", {564.0f, 98.0f}, 20.0f, StepWay::Down, {}));
            head.write({590.0f, 95.0f}, "Bright");
            place_equalizer(head, {670.0f, 4.0f, 184.0f, 166.0f}, "Equalizer");
            head.place_power(ControlKind::Toggle, {908.0f, 80.0f}, 44.0f);
            return head.finish();
        }

        /// @brief Places the six knobs of a channel in two rows, as three amplifiers have them.
        void place_channel(HeadFront& head, float x, float step, const ChannelKnobs& knobs)
        {
            constexpr float K_RADIUS = 21.0f, K_UPPER = 50.0f, K_LOWER = 130.0f;
            place_knobs(head, {x, K_UPPER}, step, K_RADIUS,
                        {{knobs.presence, "Pres"}, {knobs.master, "Master"}, {knobs.gain, "Gain"}});
            place_knobs(head, {x, K_LOWER}, step, K_RADIUS,
                        {{knobs.bass, "Bass"}, {knobs.middle, "Mid"}, {knobs.treble, "Treble"}});
        }

        /// @brief Builds a Rektifier: channel 3 leftmost, each with its switches at the right.
        PanelDescriptor rektifier(const char* id, const PanelSkin& skin)
        {
            HeadFront head(id, skin, 180.0f, 14.0f);
            constexpr std::pair<const char*, const char*> K_SWITCHES[] = {
                {"ch1_mode", "ch1_power"}, {"ch2_mode", "ch2_power"}, {"ch3_mode", "ch3_power"}};
            constexpr float K_WIDTH = 276.0f, K_SWITCH_X = 224.0f;
            head.place_power(ControlKind::Toggle, {78.0f, 50.0f}, 44.0f);
            float x = 118.0f;
            for (const int channel : {2, 1, 0})
            {
                head.mark(MarkKind::Frame, {x, 4.0f, K_WIDTH, 172.0f},
                          "Channel " + std::to_string(channel + 1));
                place_channel(head, x + 42.0f, 68.0f, K_CHANNELS[channel]);
                const std::vector<const char*> modes =
                    channel == 0 ? std::vector<const char*>{"Clean", "Pushed"}
                                 : std::vector<const char*>{"Raw", "Vintage", "Modern"};
                head.place(lever_at(K_SWITCHES[channel].first, "", {x + K_SWITCH_X, 44.0f}, 32.0f,
                                    StepWay::Down, modes));
                place_lamp(head, {x + K_SWITCH_X, 90.0f}, static_cast<float>(channel));
                head.place(lever_at(K_SWITCHES[channel].second, "", {x + K_SWITCH_X, 134.0f}, 28.0f,
                                    StepWay::Down, {"Full", "50 W"}));
                x += K_WIDTH + 6.0f;
            }
            const std::vector<const char*> rectifiers{"Diode", "Tube"};
            head.place_rear(lever_at("ch1_rectifier", "Ch 1", {}, 26.0f, StepWay::Down, rectifiers),
                            250.0f);
            head.place_rear(lever_at("ch2_rectifier", "Ch 2", {}, 26.0f, StepWay::Down, rectifiers),
                            335.0f);
            head.place_rear(lever_at("ch3_rectifier", "Ch 3", {}, 26.0f, StepWay::Down, rectifiers),
                            420.0f);
            head.place_rear(
                lever_at("power", "Main Power", {}, 28.0f, StepWay::Left, {"Bold", "Spongy"}),
                560.0f);
            return head.finish();
        }

        /// @brief Builds the Triple Krown: the power and the output, the high channel, the low
        /// one and the clean one, then the channel switch.
        PanelDescriptor triple_krown()
        {
            HeadFront head(SushiDSP::triple_krown_descriptor().id,
                           {rgba(30, 18, 20), rgba(44, 30, 32), rgba(210, 200, 186),
                            rgba(150, 138, 122), rgba(26, 18, 14), rgba(240, 232, 220)},
                           180.0f, 14.0f);
            constexpr float K_WIDTH = 224.0f;
            constexpr const char* K_NAMES[] = {"Clean", "Lo", "Hi"};
            constexpr std::pair<const char*, const char*> K_VOICES[] = {
                {"ch1_drive", "Drive"}, {"ch2_tight", "Tight"}, {"ch3_tight", "Tight"}};
            head.place_power(ControlKind::Toggle, {66.0f, 50.0f}, 44.0f);
            head.place(knob_at("amp_output", "Output", {126.0f, 130.0f}, 21.0f));
            float x = 166.0f;
            for (const int channel : {2, 1, 0})
            {
                head.mark(MarkKind::Frame, {x, 4.0f, K_WIDTH, 172.0f}, K_NAMES[channel]);
                place_channel(head, x + 42.0f, 70.0f, K_CHANNELS[channel]);
                head.place(lever_at(K_VOICES[channel].first, "", {x + 77.0f, 103.0f}, 22.0f,
                                    StepWay::Up, {}));
                head.write({x + 77.0f, 82.0f}, K_VOICES[channel].second);
                place_lamp(head, {x + 212.0f, 90.0f}, static_cast<float>(channel));
                x += K_WIDTH + 6.0f;
            }
            head.place(lever_at("channel", "Channel", {905.0f, 50.0f}, 30.0f, StepWay::Left,
                                {"Clean", "Lo", "Hi"}));
            return head.finish();
        }

        /// @brief Builds the HV-4: a slanted field with a column for each channel and a row for
        /// each control, then the slanted column of the shared ones.
        PanelDescriptor hv4()
        {
            HeadFront head(SushiDSP::hv4_descriptor().id,
                           {rgba(30, 41, 68), rgba(24, 32, 52), rgba(205, 210, 218),
                            rgba(143, 151, 163), rgba(20, 26, 40), rgba(214, 222, 238)},
                           266.0f, 14.0f);
            constexpr float K_FIRST_X = 236.0f, K_FIRST_Y = 68.0f, K_RADIUS = 15.0f;
            constexpr float K_COLUMN = 104.0f, K_ROW = 43.0f, K_SLANT = 22.0f;
            constexpr int K_ROWS = 5, K_COLUMNS = 4;
            constexpr const char* K_WORDS[K_ROWS] = {"Gain", "Volume", "Treble", "Middle", "Bass"};
            constexpr const char* K_IDS[K_ROWS][K_COLUMNS] = {
                {"ch1_gain", "ch2_gain", "gain", "ch4_gain"},
                {"ch1_volume", "ch2_volume", "volume", "ch4_volume"},
                {"ch1_treble", "ch2_treble", "treble", "ch4_treble"},
                {"ch1_middle", "ch2_middle", "middle", "ch4_middle"},
                {"ch1_bass", "ch2_bass", "bass", "ch4_bass"}};
            const auto place_of = [](float first_x, int row)
            {
                const float down = static_cast<float>(row);
                return Vec2{first_x - K_SLANT * down, K_FIRST_Y + K_ROW * down};
            };
            for (int column = 0; column < K_COLUMNS; ++column)
            {
                const float x = K_FIRST_X + K_COLUMN * static_cast<float>(column);
                head.place(step_at("channel", ControlKind::Lamp, {x + K_SLANT, 28.0f}, 8.0f,
                                   static_cast<float>(column)));
                head.write({x + K_SLANT, 11.0f}, "Ch " + std::to_string(column + 1));
                for (int row = 0; row < K_ROWS; ++row)
                {
                    const Vec2 at = place_of(x, row);
                    head.place(knob_at(K_IDS[row][column], "", at, K_RADIUS));
                    if (column + 1 < K_COLUMNS)
                    {
                        head.mark(MarkKind::Bar, {at.x + 23.0f, at.y - 8.0f, 58.0f, 16.0f},
                                  K_WORDS[row]);
                    }
                }
            }
            for (const std::pair<const char*, float>& bright :
                 {std::pair<const char*, float>{"ch1_bright", K_FIRST_X},
                  std::pair<const char*, float>{"ch2_bright", K_FIRST_X + K_COLUMN}})
            {
                const float x = bright.second - 30.0f;
                head.place(lever_at(bright.first, "", {x, 29.0f}, 22.0f, StepWay::Up, {}));
                head.write({x, 11.0f}, "Bright");
            }
            const auto shared = [&head, &place_of](const char* id, const char* word, int row)
            {
                const Vec2 at = place_of(720.0f, row);
                head.place(knob_at(id, "", at, K_RADIUS));
                head.mark(MarkKind::Bar, {at.x - 87.0f, at.y - 8.0f, 64.0f, 16.0f}, word);
            };
            shared("master", "Master", 0);
            shared("presence", "Presence", 2);
            shared("deep", "Deep", 3);
            head.place_power(ControlKind::Rocker, {884.0f, 66.0f}, 60.0f);
            return head.finish();
        }
    } // namespace

    std::vector<PanelDescriptor> amplifier_panels()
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
