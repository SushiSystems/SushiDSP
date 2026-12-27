/**************************************************************************/
/* test_behaviour.cpp                                                     */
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
 * @file test_behaviour.cpp
 * @brief Tests what the Mark VK node promises beside the contract every amplifier keeps.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include <SushiDSP/nodes/mark5k/mark5k.hpp>

#include "support/amplifier_bench.hpp"
#include "support/amplifier_contract.hpp"

namespace
{
    /// @brief Holds the Mark VK for the checks every amplifier keeps.
    struct Mark5kUnderTest
    {
            /// @brief Returns the descriptor.
            static const SushiDSP::NodeDescriptor& descriptor()
            {
                return SushiDSP::mark5k_descriptor();
            }

            /// @brief Returns every sound the switches choose.
            static std::vector<TestSupport::Voice> voices()
            {
                return {{"Clean", {{"channel", 0.0f}}},
                        {"Fat", {{"channel", 0.0f}, {"ch1_mode", 1.0f}}},
                        {"TweedBold", {{"channel", 0.0f}, {"ch1_mode", 2.0f}, {"ch1_bold", 1.0f}}},
                        {"Edge", {{"channel", 1.0f}, {"ch2_mode", 0.0f}}},
                        {"Crunch", {{"channel", 1.0f}}},
                        {"MarkOne", {{"channel", 1.0f}, {"ch2_mode", 2.0f}}},
                        {"MarkTwo", {}},
                        {"MarkFour", {{"ch3_mode", 1.0f}}},
                        {"ExtremeBright", {{"ch3_mode", 2.0f}, {"ch3_bright", 1.0f}}}};
            }

            /// @brief Returns which controls work in which voice.
            static std::vector<TestSupport::WorkingControls> controls()
            {
                return {
                    {{},
                     {"ch3_gain", "ch3_treble", "ch3_middle", "ch3_bass", "ch3_presence",
                      "ch3_master", "ch3_mode", "ch3_power", "ch3_bright", "eq_80", "eq_240",
                      "eq_750", "eq_2200", "eq_6600", "input_trim", "output", "channel"},
                     {"ch1_gain", "ch1_treble", "ch1_middle", "ch1_bass", "ch1_presence",
                      "ch1_master", "ch1_mode", "ch1_power", "ch2_gain", "ch2_treble", "ch2_middle",
                      "ch2_bass", "ch2_presence", "ch2_master", "ch2_mode", "ch2_power",
                      "ch1_bold"}},
                    {{{"channel", 1.0f}},
                     {"ch2_gain", "ch2_treble", "ch2_middle", "ch2_bass", "ch2_presence",
                      "ch2_master", "ch2_mode", "ch2_power"},
                     {"ch1_gain", "ch1_treble", "ch1_middle", "ch1_bass", "ch1_presence",
                      "ch1_master", "ch1_mode", "ch3_gain", "ch3_treble", "ch3_middle", "ch3_bass",
                      "ch3_presence", "ch3_master", "ch3_mode", "ch1_bold", "ch3_bright"}},
                    {{{"channel", 0.0f}},
                     {"ch1_gain", "ch1_treble", "ch1_middle", "ch1_bass", "ch1_presence",
                      "ch1_master", "ch1_mode", "ch1_power", "ch1_bold"},
                     {"ch2_gain", "ch2_treble", "ch2_middle", "ch2_bass", "ch2_presence",
                      "ch2_master", "ch2_mode", "ch3_gain", "ch3_treble", "ch3_middle", "ch3_bass",
                      "ch3_presence", "ch3_master", "ch3_mode", "ch3_bright"}},
                    {{{"eq_750", 1.0f}}, {"ch3_equalizer"}, {"ch1_equalizer", "ch2_equalizer"}},
                    {{{"channel", 0.0f}, {"eq_750", 1.0f}}, {"ch1_equalizer"}, {"ch3_equalizer"}},
                    {{{"channel", 1.0f}, {"eq_750", 1.0f}}, {"ch2_equalizer"}, {"ch3_equalizer"}},
                    {{{"ch3_equalizer", 0.0f}},
                     {"ch3_gain"},
                     {"eq_80", "eq_240", "eq_750", "eq_2200", "eq_6600"}}};
            }
    };

    /// @brief The whole preamplifier solved at once from the schematic's parts and the 12AX7's
    /// small-signal model.
    /// @see modules/foundation/circuits/README.md, "Schematic gains"
    const std::vector<TestSupport::SchematicGains> K_SCHEMATIC_GAINS{
        {"Clean", {{"channel", 0.0f}}, {10.26, 9.01, 8.19, 20.90, 26.05}},
        {"Crunch", {{"channel", 1.0f}}, {17.50, 17.29, 22.44, 23.33, 20.34}},
        {"MarkTwo", {}, {31.38, 41.34, 55.72, 58.51, 52.12}}};
} // namespace

INSTANTIATE_TYPED_TEST_SUITE_P(MarkVK, Small_AmplifierContract, Mark5kUnderTest);
INSTANTIATE_TYPED_TEST_SUITE_P(MarkVK, Medium_AmplifierContract, Mark5kUnderTest);

TEST(Small_Mark5k, ThePanelListsItsControlsInTheOrderPresetsHold)
{
    EXPECT_EQ(
        TestSupport::parameter_ids(Mark5kUnderTest::descriptor()),
        (std::vector<std::string>{
            "channel",    "ch1_gain", "ch1_treble",    "ch1_middle", "ch1_bass", "ch1_presence",
            "ch1_master", "ch1_mode", "ch1_equalizer", "ch1_power",  "ch2_gain", "ch2_treble",
            "ch2_middle", "ch2_bass", "ch2_presence",  "ch2_master", "ch2_mode", "ch2_equalizer",
            "ch2_power",  "ch3_gain", "ch3_treble",    "ch3_middle", "ch3_bass", "ch3_presence",
            "ch3_master", "ch3_mode", "ch3_equalizer", "ch3_power",  "ch1_bold", "ch3_bright",
            "eq_80",      "eq_240",   "eq_750",        "eq_2200",    "eq_6600",  "input_trim",
            "output"}));
}

TEST(Medium_Mark5k, EveryChannelAmplifiesWhatItsSchematicGives)
{
    TestSupport::expect_schematic_gains(TestSupport::AmplifierBench(Mark5kUnderTest::descriptor()),
                                        K_SCHEMATIC_GAINS);
}

TEST(Medium_Mark5k, TheCleanModeIsCleanerThanCrunch)
{
    const TestSupport::AmplifierBench bench(Mark5kUnderTest::descriptor());

    EXPECT_LT(TestSupport::distortion_percent(bench, {{"channel", 0.0f}}, 0.05f),
              TestSupport::distortion_percent(bench, {{"channel", 1.0f}}, 0.05f));
}

TEST(Medium_Mark5k, FortyFiveWattsAreLouderThanTenAndQuieterThanNinety)
{
    const TestSupport::AmplifierBench bench(Mark5kUnderTest::descriptor());
    const std::vector<float> stimulus = TestSupport::three_tones(80, 0.5f);

    const double ninety =
        TestSupport::rms_from(bench.render({{"ch3_power", 0.0f}}, stimulus), 10240);
    const double forty_five =
        TestSupport::rms_from(bench.render({{"ch3_power", 1.0f}}, stimulus), 10240);
    const double ten = TestSupport::rms_from(bench.render({{"ch3_power", 2.0f}}, stimulus), 10240);

    EXPECT_LT(forty_five, ninety);
    EXPECT_GT(forty_five, ten);
}
