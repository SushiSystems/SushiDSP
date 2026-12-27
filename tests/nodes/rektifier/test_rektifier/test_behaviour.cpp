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
 * @brief Tests what the Rektifier node promises beside the contract every amplifier keeps.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include <SushiDSP/nodes/rektifier/rektifier.hpp>

#include "support/amplifier_bench.hpp"
#include "support/amplifier_contract.hpp"

namespace
{
    /// @brief Holds the Rektifier for the checks every amplifier keeps.
    struct RektifierUnderTest
    {
            /// @brief Returns the descriptor.
            static const SushiDSP::NodeDescriptor& descriptor()
            {
                return SushiDSP::dual_rektifier_descriptor();
            }

            /// @brief Returns every sound the switches choose.
            static std::vector<TestSupport::Voice> voices()
            {
                return {{"Clean", {{"channel", 0.0f}}},
                        {"Pushed", {{"channel", 0.0f}, {"ch1_mode", 1.0f}}},
                        {"Raw", {{"channel", 1.0f}, {"ch2_mode", 0.0f}}},
                        {"Vintage", {{"channel", 1.0f}}},
                        {"SecondModern", {{"channel", 1.0f}, {"ch2_mode", 2.0f}}},
                        {"ThirdVintage", {{"ch3_mode", 1.0f}}},
                        {"Modern", {}},
                        {"SpongyTube", {{"ch3_rectifier", 1.0f}, {"power", 1.0f}}},
                        {"FiftyWatts", {{"ch3_power", 1.0f}}}};
            }

            /// @brief Returns which controls work in which voice.
            static std::vector<TestSupport::WorkingControls> controls()
            {
                return {{{},
                         {"ch3_gain", "ch3_treble", "ch3_middle", "ch3_bass", "ch3_presence",
                          "ch3_master", "ch3_mode", "ch3_rectifier", "ch3_power", "power",
                          "input_trim", "output", "channel"},
                         {"ch1_gain", "ch1_treble", "ch1_middle", "ch1_bass", "ch1_presence",
                          "ch1_master", "ch1_mode", "ch1_rectifier", "ch1_power", "ch2_gain",
                          "ch2_treble", "ch2_middle", "ch2_bass", "ch2_presence", "ch2_master",
                          "ch2_mode", "ch2_rectifier", "ch2_power"}},
                        {{{"channel", 1.0f}},
                         {"ch2_gain", "ch2_treble", "ch2_middle", "ch2_bass", "ch2_presence",
                          "ch2_master", "ch2_mode", "ch2_rectifier", "ch2_power"},
                         {"ch1_gain", "ch1_treble", "ch1_middle", "ch1_bass", "ch1_presence",
                          "ch1_master", "ch1_mode", "ch3_gain", "ch3_treble", "ch3_middle",
                          "ch3_bass", "ch3_presence", "ch3_master", "ch3_mode"}},
                        {{{"channel", 1.0f}, {"ch2_mode", 2.0f}}, {"ch2_gain"}, {"ch2_presence"}},
                        {{{"channel", 0.0f}},
                         {"ch1_gain", "ch1_treble", "ch1_middle", "ch1_bass", "ch1_presence",
                          "ch1_master", "ch1_mode", "ch1_rectifier", "ch1_power"},
                         {"ch2_gain", "ch2_treble", "ch2_middle", "ch2_bass", "ch2_presence",
                          "ch2_master", "ch2_mode", "ch3_gain", "ch3_treble", "ch3_middle",
                          "ch3_bass", "ch3_presence", "ch3_master", "ch3_mode"}}};
            }
    };

    /// @brief The whole preamplifier solved at once from the schematic's parts and the 12AX7's
    /// small-signal model.
    /// @see modules/foundation/circuits/README.md, "Schematic gains"
    const std::vector<TestSupport::SchematicGains> K_SCHEMATIC_GAINS{
        {"Clean", {{"channel", 0.0f}}, {-6.84, -9.53, -12.65, -1.31, 0.69}},
        {"Pushed", {{"channel", 0.0f}, {"ch1_mode", 1.0f}}, {-2.21, 1.17, 0.24, 4.64, 5.27}},
        {"Raw", {{"channel", 1.0f}, {"ch2_mode", 0.0f}}, {11.61, 13.82, 11.70, 13.04, 7.84}},
        {"Vintage", {{"channel", 1.0f}}, {21.86, 26.89, 27.39, 26.51, 17.94}},
        {"Modern", {}, {21.80, 26.72, 30.42, 30.52, 21.77}}};
} // namespace

INSTANTIATE_TYPED_TEST_SUITE_P(Rektifier, Small_AmplifierContract, RektifierUnderTest);
INSTANTIATE_TYPED_TEST_SUITE_P(Rektifier, Medium_AmplifierContract, RektifierUnderTest);

TEST(Small_Rektifier, ThePanelListsItsControlsInTheOrderPresetsHold)
{
    EXPECT_EQ(
        TestSupport::parameter_ids(RektifierUnderTest::descriptor()),
        (std::vector<std::string>{
            "channel",    "ch1_gain", "ch1_treble",    "ch1_middle", "ch1_bass", "ch1_presence",
            "ch1_master", "ch1_mode", "ch1_rectifier", "ch1_power",  "ch2_gain", "ch2_treble",
            "ch2_middle", "ch2_bass", "ch2_presence",  "ch2_master", "ch2_mode", "ch2_rectifier",
            "ch2_power",  "ch3_gain", "ch3_treble",    "ch3_middle", "ch3_bass", "ch3_presence",
            "ch3_master", "ch3_mode", "ch3_rectifier", "ch3_power",  "power",    "input_trim",
            "output"}));
}

TEST(Medium_Rektifier, EveryChannelAmplifiesWhatItsSchematicGives)
{
    TestSupport::expect_schematic_gains(
        TestSupport::AmplifierBench(RektifierUnderTest::descriptor()), K_SCHEMATIC_GAINS);
}

TEST(Medium_Rektifier, TheCleanChannelIsCleanerThanModern)
{
    const TestSupport::AmplifierBench bench(RektifierUnderTest::descriptor());

    EXPECT_LT(TestSupport::distortion_percent(bench, {{"channel", 0.0f}}, 0.05f),
              TestSupport::distortion_percent(bench, {{"channel", 2.0f}}, 0.05f));
}

TEST(Medium_Rektifier, TubeRectifiersAreQuieterThanSilicon)
{
    const TestSupport::AmplifierBench bench(RektifierUnderTest::descriptor());
    const std::vector<float> stimulus = TestSupport::three_tones(80, 0.5f);

    EXPECT_LT(TestSupport::rms_from(bench.render({{"ch3_rectifier", 1.0f}}, stimulus), 10240),
              TestSupport::rms_from(bench.render({{"ch3_rectifier", 0.0f}}, stimulus), 10240));
}

TEST(Medium_Rektifier, OnePairOfTubesPlaysFiftyOfTheDualsHundredWatts)
{
    // 50 W against 100 W is the square root of one half; a quiet note leaves the supplies at rest.
    const std::vector<float> stimulus = TestSupport::three_tones(40, 1.0e-4f);
    const TestSupport::AmplifierBench dual(SushiDSP::dual_rektifier_descriptor());

    const double ratio = TestSupport::rms_from(dual.render({{"ch3_power", 1.0f}}, stimulus), 5120) /
                         TestSupport::rms_from(dual.render({}, stimulus), 5120);

    EXPECT_NEAR(ratio, 0.7071, 0.01);
}

TEST(Medium_Rektifier, TheTripleIsLouderThanTheDualByItsThirdPairOfTubes)
{
    // 150 W against 100 W is the square root of 1.5; a quiet note leaves the supplies at rest.
    const std::vector<float> stimulus = TestSupport::three_tones(40, 1.0e-4f);
    const TestSupport::AmplifierBench dual(SushiDSP::dual_rektifier_descriptor());
    const TestSupport::AmplifierBench triple(SushiDSP::triple_rektifier_descriptor());

    const double ratio = TestSupport::rms_from(triple.render({}, stimulus), 5120) /
                         TestSupport::rms_from(dual.render({}, stimulus), 5120);

    EXPECT_NEAR(ratio, 1.2247, 0.01);
}
