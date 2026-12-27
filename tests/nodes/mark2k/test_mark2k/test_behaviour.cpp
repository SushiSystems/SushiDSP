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
 * @brief Tests what the Mark IIK node promises beside the contract every amplifier keeps.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include <SushiDSP/nodes/mark2k/mark2k.hpp>

#include "support/amplifier_bench.hpp"
#include "support/amplifier_contract.hpp"

namespace
{
    /// @brief Holds the Mark IIK for the checks every amplifier keeps.
    struct Mark2kUnderTest
    {
            /// @brief Returns the descriptor.
            static const SushiDSP::NodeDescriptor& descriptor()
            {
                return SushiDSP::mark2k_descriptor();
            }

            /// @brief Returns every sound the switches choose.
            static std::vector<TestSupport::Voice> voices()
            {
                return {{"Lead", {}},
                        {"LeadBright", {{"bright", 1.0f}, {"lead_bright", 1.0f}}},
                        {"LeadDeep", {{"deep", 1.0f}, {"bass_shift", 1.0f}}},
                        {"Rhythm", {{"channel", 0.0f}}},
                        {"RhythmShifted",
                         {{"channel", 0.0f},
                          {"treble_shift", 1.0f},
                          {"bass_shift", 1.0f},
                          {"bright", 1.0f}}},
                        {"LowPower", {{"power", 1.0f}}}};
            }

            /// @brief Returns which controls work in which voice.
            static std::vector<TestSupport::WorkingControls> controls()
            {
                return {
                    {{},
                     {"volume_1",    "treble", "bass",       "middle", "master_1",   "presence",
                      "bright",      "deep",   "bass_shift", "power",  "lead_drive", "lead_master",
                      "lead_bright", "eq_80",  "eq_240",     "eq_750", "eq_2200",    "eq_6600",
                      "input_trim",  "output", "channel"},
                     {"treble_shift"}},
                    {{{"channel", 0.0f}},
                     {"volume_1", "treble", "bass", "middle", "master_1", "presence", "bright",
                      "deep", "bass_shift", "power", "treble_shift"},
                     {"lead_drive", "lead_master", "lead_bright"}},
                    {{{"eq_750", 1.0f}}, {"eq_mode"}, {}},
                    {{{"eq_mode", 0.0f}},
                     {"volume_1"},
                     {"eq_80", "eq_240", "eq_750", "eq_2200", "eq_6600"}}};
            }
    };

    /// @brief The whole preamplifier solved at once from the schematic's parts and the 12AX7's
    /// small-signal model.
    /// @see modules/foundation/circuits/README.md, "Schematic gains"
    const std::vector<TestSupport::SchematicGains> K_SCHEMATIC_GAINS{
        {"Lead", {}, {18.77, 17.14, 21.10, 18.95, 11.28}},
        {"Rhythm", {{"channel", 0.0f}}, {-2.65, -5.00, -8.51, -0.50, 0.57}}};
} // namespace

INSTANTIATE_TYPED_TEST_SUITE_P(MarkIIK, Small_AmplifierContract, Mark2kUnderTest);
INSTANTIATE_TYPED_TEST_SUITE_P(MarkIIK, Medium_AmplifierContract, Mark2kUnderTest);

TEST(Small_Mark2k, ThePanelListsItsControlsInTheOrderPresetsHold)
{
    EXPECT_EQ(TestSupport::parameter_ids(Mark2kUnderTest::descriptor()),
              (std::vector<std::string>{"volume_1",   "treble",      "bass",     "middle",
                                        "lead_drive", "lead_master", "master_1", "presence",
                                        "eq_80",      "eq_240",      "eq_750",   "eq_2200",
                                        "eq_6600",    "input_trim",  "output",   "bright",
                                        "deep",       "eq_mode",     "channel",  "treble_shift",
                                        "bass_shift", "lead_bright", "power"}));
}

TEST(Medium_Mark2k, BothChannelsAmplifyWhatTheirSchematicGives)
{
    TestSupport::expect_schematic_gains(TestSupport::AmplifierBench(Mark2kUnderTest::descriptor()),
                                        K_SCHEMATIC_GAINS);
}

TEST(Medium_Mark2k, TheRhythmChannelIsCleanerThanTheLead)
{
    const TestSupport::AmplifierBench bench(Mark2kUnderTest::descriptor());

    EXPECT_LT(TestSupport::distortion_percent(bench, {{"channel", 0.0f}}, 0.05f),
              TestSupport::distortion_percent(bench, {{"channel", 1.0f}}, 0.05f));
}

TEST(Medium_Mark2k, FifteenWattsAreQuieterThanSeventyFive)
{
    const TestSupport::AmplifierBench bench(Mark2kUnderTest::descriptor());
    const std::vector<float> stimulus = TestSupport::three_tones(80, 0.5f);

    EXPECT_LT(TestSupport::rms_from(bench.render({{"power", 1.0f}}, stimulus), 10240),
              TestSupport::rms_from(bench.render({{"power", 0.0f}}, stimulus), 10240));
}
