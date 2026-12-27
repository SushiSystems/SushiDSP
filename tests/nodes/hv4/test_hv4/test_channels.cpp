/**************************************************************************/
/* test_channels.cpp                                                      */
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
 * @file test_channels.cpp
 * @brief Tests the four channels of the Hv4 node.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include <SushiDSP/nodes/hv4/hv4.hpp>

#include "support/amplifier_bench.hpp"
#include "support/amplifier_contract.hpp"

namespace
{
    /// @brief Holds the HV-4 for the checks every amplifier keeps.
    struct Hv4UnderTest
    {
            /// @brief Returns the descriptor.
            static const SushiDSP::NodeDescriptor& descriptor()
            {
                return SushiDSP::hv4_descriptor();
            }

            /// @brief Returns every sound the switches choose.
            static std::vector<TestSupport::Voice> voices()
            {
                return {{"Ch1", {{"channel", 0.0f}}},
                        {"Ch1Bright", {{"channel", 0.0f}, {"ch1_bright", 1.0f}}},
                        {"Ch2", {{"channel", 1.0f}}},
                        {"Ch2Bright", {{"channel", 1.0f}, {"ch2_bright", 1.0f}}},
                        {"Ch3", {}},
                        {"Ch4", {{"channel", 3.0f}}}};
            }

            /// @brief Returns which controls work in which voice.
            static std::vector<TestSupport::WorkingControls> controls()
            {
                return {{{},
                         {"gain", "bass", "middle", "treble", "volume", "deep", "presence",
                          "master", "input_trim", "output", "channel"},
                         {"ch1_gain", "ch1_bass", "ch1_middle", "ch1_treble", "ch1_volume",
                          "ch1_bright", "ch2_gain", "ch2_bass", "ch2_middle", "ch2_treble",
                          "ch2_volume", "ch2_bright", "ch4_gain", "ch4_bass", "ch4_middle",
                          "ch4_treble", "ch4_volume"}},
                        {{{"channel", 0.0f}},
                         {"ch1_gain", "ch1_bass", "ch1_middle", "ch1_treble", "ch1_volume",
                          "ch1_bright"},
                         {"gain", "bass", "middle", "treble", "volume", "ch2_gain", "ch2_bass",
                          "ch2_middle", "ch2_treble", "ch2_volume", "ch2_bright", "ch4_gain",
                          "ch4_bass", "ch4_middle", "ch4_treble", "ch4_volume"}},
                        {{{"channel", 1.0f}},
                         {"ch2_gain", "ch2_bass", "ch2_middle", "ch2_treble", "ch2_volume",
                          "ch2_bright"},
                         {"gain", "bass", "middle", "treble", "volume", "ch1_gain", "ch1_bass",
                          "ch1_middle", "ch1_treble", "ch1_volume", "ch1_bright", "ch4_gain",
                          "ch4_bass", "ch4_middle", "ch4_treble", "ch4_volume"}},
                        {{{"channel", 3.0f}},
                         {"ch4_gain", "ch4_bass", "ch4_middle", "ch4_treble", "ch4_volume"},
                         {"gain", "bass", "middle", "treble", "volume", "ch1_gain", "ch1_bass",
                          "ch1_middle", "ch1_treble", "ch1_volume", "ch1_bright", "ch2_gain",
                          "ch2_bass", "ch2_middle", "ch2_treble", "ch2_volume", "ch2_bright"}}};
            }
    };

    /// @brief The whole preamplifier solved at once from the drawing's parts and the 12AX7's
    /// small-signal model.
    /// @see modules/foundation/circuits/README.md, "Schematic gains"
    const std::vector<TestSupport::SchematicGains> K_SCHEMATIC_GAINS{
        {"Ch1", {{"channel", 0.0f}}, {14.09, 15.00, 17.68, 21.97, 21.68}},
        {"Ch1, Bright",
         {{"channel", 0.0f}, {"ch1_bright", 1.0f}},
         {13.88, 15.12, 19.60, 25.28, 24.68}},
        {"Ch1, Gain full",
         {{"channel", 0.0f}, {"ch1_gain", 1.0f}},
         {19.26, 20.10, 22.34, 25.68, 24.73}},
        {"Ch2", {{"channel", 1.0f}}, {23.47, 29.77, 38.96, 41.46, 37.34}},
        {"Ch2, Bright",
         {{"channel", 1.0f}, {"ch2_bright", 1.0f}},
         {23.22, 29.68, 40.96, 47.18, 44.82}},
        {"Ch2, Gain full",
         {{"channel", 1.0f}, {"ch2_gain", 1.0f}},
         {29.16, 35.26, 42.39, 42.77, 38.21}},
        {"Ch4", {{"channel", 3.0f}}, {46.33, 57.66, 64.42, 64.74, 58.93}},
        {"Ch4, Gain full",
         {{"channel", 3.0f}, {"ch4_gain", 1.0f}},
         {49.63, 60.78, 66.97, 67.11, 61.16}}};

    /// @brief How far the channels stand above the drawing, channel 3's level.
    /// @see modules/nodes/hv4/README.md, "The level ahead of V3a"
    constexpr double K_LEVEL_DB = -20.1;
} // namespace

INSTANTIATE_TYPED_TEST_SUITE_P(Hv4, Small_AmplifierContract, Hv4UnderTest);
INSTANTIATE_TYPED_TEST_SUITE_P(Hv4, Medium_AmplifierContract, Hv4UnderTest);

TEST(Small_Hv4, ThePanelListsItsControlsInTheOrderPresetsHold)
{
    EXPECT_EQ(TestSupport::parameter_ids(Hv4UnderTest::descriptor()),
              (std::vector<std::string>{
                  "gain",     "bass",       "middle",     "treble",     "volume",     "deep",
                  "presence", "master",     "input_trim", "output",     "channel",    "ch1_gain",
                  "ch1_bass", "ch1_middle", "ch1_treble", "ch1_volume", "ch1_bright", "ch2_gain",
                  "ch2_bass", "ch2_middle", "ch2_treble", "ch2_volume", "ch2_bright", "ch4_gain",
                  "ch4_bass", "ch4_middle", "ch4_treble", "ch4_volume"}));
}

TEST(Medium_Hv4, ChannelsOneTwoAndFourAmplifyWhatTheirDrawingGives)
{
    TestSupport::expect_schematic_gains(TestSupport::AmplifierBench(Hv4UnderTest::descriptor()),
                                        K_SCHEMATIC_GAINS, K_LEVEL_DB);
}

TEST(Medium_Hv4, EachChannelHasMoreGainThanTheOneBefore)
{
    const TestSupport::AmplifierBench bench(Hv4UnderTest::descriptor());
    const double first = TestSupport::send_gains_db(bench, {{"channel", 0.0f}})[2];
    const double second = TestSupport::send_gains_db(bench, {{"channel", 1.0f}})[2];
    const double third = TestSupport::send_gains_db(bench, {{"channel", 2.0f}})[2];
    const double fourth = TestSupport::send_gains_db(bench, {{"channel", 3.0f}})[2];

    EXPECT_LT(first, second);
    EXPECT_LT(second, third);
    EXPECT_LT(third, fourth);
}

TEST(Medium_Hv4, TheFirstChannelIsTheCleanest)
{
    const TestSupport::AmplifierBench bench(Hv4UnderTest::descriptor());
    const double first = TestSupport::distortion_percent(bench, {{"channel", 0.0f}}, 0.02f);

    EXPECT_LT(first, TestSupport::distortion_percent(bench, {{"channel", 1.0f}}, 0.02f));
    EXPECT_LT(first, TestSupport::distortion_percent(bench, {{"channel", 2.0f}}, 0.02f));
    EXPECT_LT(first, TestSupport::distortion_percent(bench, {{"channel", 3.0f}}, 0.02f));
}
