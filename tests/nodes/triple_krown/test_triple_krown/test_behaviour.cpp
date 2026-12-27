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
 * @brief Tests what the Triple Krown node promises beside the contract every amplifier keeps.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <array>
#include <string>
#include <vector>

#include <SushiDSP/nodes/triple_krown/triple_krown.hpp>

#include "support/amplifier_bench.hpp"
#include "support/amplifier_contract.hpp"

namespace
{
    /// @brief Holds the Triple Krown for the checks every amplifier keeps.
    struct TripleKrownUnderTest
    {
            /// @brief Returns the descriptor.
            static const SushiDSP::NodeDescriptor& descriptor()
            {
                return SushiDSP::triple_krown_descriptor();
            }

            /// @brief Returns every sound the switches choose.
            static std::vector<TestSupport::Voice> voices()
            {
                return {{"Clean", {{"channel", 0.0f}}},
                        {"CleanDrive", {{"channel", 0.0f}, {"ch1_drive", 1.0f}}},
                        {"Lo", {{"channel", 1.0f}}},
                        {"LoTight", {{"channel", 1.0f}, {"ch2_tight", 1.0f}}},
                        {"Hi", {}},
                        {"HiTight", {{"ch3_tight", 1.0f}}}};
            }

            /// @brief Returns which controls work in which voice.
            static std::vector<TestSupport::WorkingControls> controls()
            {
                return {
                    {{},
                     {"ch3_gain", "ch3_treble", "ch3_middle", "ch3_bass", "ch3_presence",
                      "ch3_master", "ch3_tight", "amp_output", "input_trim", "output", "channel"},
                     {"ch1_gain", "ch1_treble", "ch1_middle", "ch1_bass", "ch1_presence",
                      "ch1_master", "ch1_drive", "ch2_gain", "ch2_treble", "ch2_middle", "ch2_bass",
                      "ch2_presence", "ch2_master", "ch2_tight"}},
                    {{{"channel", 1.0f}},
                     {"ch2_gain", "ch2_treble", "ch2_middle", "ch2_bass", "ch2_presence",
                      "ch2_master", "ch2_tight"},
                     {"ch1_gain", "ch1_treble", "ch1_middle", "ch1_bass", "ch1_presence",
                      "ch1_master", "ch1_drive", "ch3_gain", "ch3_treble", "ch3_middle", "ch3_bass",
                      "ch3_presence", "ch3_master", "ch3_tight"}},
                    {{{"channel", 0.0f}},
                     {"ch1_gain", "ch1_treble", "ch1_middle", "ch1_bass", "ch1_presence",
                      "ch1_master", "ch1_drive"},
                     {"ch2_gain", "ch2_treble", "ch2_middle", "ch2_bass", "ch2_presence",
                      "ch2_master", "ch2_tight", "ch3_gain", "ch3_treble", "ch3_middle", "ch3_bass",
                      "ch3_presence", "ch3_master", "ch3_tight"}}};
            }
    };
} // namespace

INSTANTIATE_TYPED_TEST_SUITE_P(TripleKrown, Small_AmplifierContract, TripleKrownUnderTest);
INSTANTIATE_TYPED_TEST_SUITE_P(TripleKrown, Medium_AmplifierContract, TripleKrownUnderTest);

TEST(Small_TripleKrown, ThePanelListsItsControlsInTheOrderPresetsHold)
{
    EXPECT_EQ(TestSupport::parameter_ids(TripleKrownUnderTest::descriptor()),
              (std::vector<std::string>{
                  "channel",      "ch1_gain",   "ch1_treble",   "ch1_middle", "ch1_bass",
                  "ch1_presence", "ch1_master", "ch1_drive",    "ch2_gain",   "ch2_treble",
                  "ch2_middle",   "ch2_bass",   "ch2_presence", "ch2_master", "ch2_tight",
                  "ch3_gain",     "ch3_treble", "ch3_middle",   "ch3_bass",   "ch3_presence",
                  "ch3_master",   "ch3_tight",  "amp_output",   "input_trim", "output"}));
}

TEST(Medium_TripleKrown, TheCleanChannelIsCleanerThanLo)
{
    const TestSupport::AmplifierBench bench(TripleKrownUnderTest::descriptor());

    EXPECT_LT(TestSupport::distortion_percent(bench, {{"channel", 0.0f}}, 0.05f),
              TestSupport::distortion_percent(bench, {{"channel", 1.0f}}, 0.05f));
}

TEST(Medium_TripleKrown, TightTakesMoreFromTheLowsThanFromTheMiddle)
{
    const TestSupport::AmplifierBench bench(TripleKrownUnderTest::descriptor());
    const std::array<double, 5> loose = TestSupport::send_gains_db(bench, {{"ch3_tight", 0.0f}});
    const std::array<double, 5> tight = TestSupport::send_gains_db(bench, {{"ch3_tight", 1.0f}});

    EXPECT_GT(loose[0] - tight[0], loose[2] - tight[2] + 6.0);
}
