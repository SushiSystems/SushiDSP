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
 * @brief Tests what the 5051 node promises beside the contract every amplifier keeps.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include <SushiDSP/nodes/amp5051/amp5051.hpp>

#include "support/amplifier_bench.hpp"
#include "support/amplifier_contract.hpp"

namespace
{
    /// @brief Holds the 5051 for the checks every amplifier keeps.
    struct Amp5051UnderTest
    {
            /// @brief Returns the descriptor.
            static const SushiDSP::NodeDescriptor& descriptor()
            {
                return SushiDSP::amp5051_descriptor();
            }

            /// @brief Returns every sound the switches choose.
            static std::vector<TestSupport::Voice> voices()
            {
                return {{"Lead", {}},
                        {"Rhythm", {{"channel", 0.0f}}},
                        {"RhythmBright", {{"channel", 0.0f}, {"bright", 1.0f}}},
                        {"RhythmCrunch", {{"channel", 0.0f}, {"crunch", 1.0f}}},
                        {"RhythmBrightCrunch",
                         {{"channel", 0.0f}, {"bright", 1.0f}, {"crunch", 1.0f}}}};
            }

            /// @brief Returns which controls work in which voice.
            static std::vector<TestSupport::WorkingControls> controls()
            {
                return {{{},
                         {"pre_gain", "low", "mid", "high", "post_gain", "resonance", "presence",
                          "input_trim", "output", "channel"},
                         {"rhythm_pre_gain", "rhythm_post_gain", "bright", "crunch"}},
                        {{{"channel", 0.0f}},
                         {"rhythm_pre_gain", "low", "mid", "high", "rhythm_post_gain", "resonance",
                          "presence", "bright", "crunch"},
                         {"pre_gain", "post_gain"}}};
            }
    };

    /// @brief The whole preamplifier solved at once from the schematic's parts and the 12AX7's
    /// small-signal model.
    /// @see modules/foundation/circuits/README.md, "Schematic gains"
    const std::vector<TestSupport::SchematicGains> K_SCHEMATIC_GAINS{
        {"Lead", {}, {27.75, 33.11, 41.04, 38.84, 28.26}}};
} // namespace

INSTANTIATE_TYPED_TEST_SUITE_P(5051, Small_AmplifierContract, Amp5051UnderTest);
INSTANTIATE_TYPED_TEST_SUITE_P(5051, Medium_AmplifierContract, Amp5051UnderTest);

TEST(Small_Amp5051, ThePanelListsItsControlsInTheOrderPresetsHold)
{
    EXPECT_EQ(
        TestSupport::parameter_ids(Amp5051UnderTest::descriptor()),
        (std::vector<std::string>{"pre_gain", "low", "mid", "high", "post_gain", "resonance",
                                  "presence", "input_trim", "output", "channel", "rhythm_pre_gain",
                                  "rhythm_post_gain", "bright", "crunch"}));
}

TEST(Medium_Amp5051, TheLeadChannelAmplifiesAsMuchAsItsSchematic)
{
    TestSupport::expect_schematic_gains(TestSupport::AmplifierBench(Amp5051UnderTest::descriptor()),
                                        K_SCHEMATIC_GAINS);
}

TEST(Medium_Amp5051, TheRhythmChannelIsCleanerThanTheLead)
{
    const TestSupport::AmplifierBench bench(Amp5051UnderTest::descriptor());

    EXPECT_LT(TestSupport::distortion_percent(bench, {{"channel", 0.0f}}, 0.05f),
              TestSupport::distortion_percent(bench, {{"channel", 1.0f}}, 0.05f));
}

TEST(Medium_Amp5051, CrunchDistortsTheRhythmChannelMore)
{
    const TestSupport::AmplifierBench bench(Amp5051UnderTest::descriptor());

    EXPECT_LT(TestSupport::distortion_percent(bench, {{"channel", 0.0f}}, 0.05f),
              TestSupport::distortion_percent(bench, {{"channel", 0.0f}, {"crunch", 1.0f}}, 0.05f));
}
