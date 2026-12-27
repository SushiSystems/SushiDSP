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
 * @brief Tests what the JMC 90 node promises beside the contract every amplifier keeps.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include <SushiDSP/nodes/jmc90/jmc90.hpp>

#include "support/amplifier_bench.hpp"
#include "support/amplifier_contract.hpp"

namespace
{
    /// @brief Holds the JMC 90 for the checks every amplifier keeps.
    struct Jmc90UnderTest
    {
            /// @brief Returns the descriptor.
            static const SushiDSP::NodeDescriptor& descriptor()
            {
                return SushiDSP::jmc90_descriptor();
            }

            /// @brief Returns every sound the switches choose.
            static std::vector<TestSupport::Voice> voices()
            {
                return {{"A", {{"channel", 0.0f}}}, {"B", {}}, {"LowPower", {{"power", 1.0f}}}};
            }

            /// @brief Returns which controls work in which voice.
            static std::vector<TestSupport::WorkingControls> controls()
            {
                return {{{},
                         {"gain", "treble", "middle", "bass", "presence", "master_b", "power",
                          "input_trim", "output", "channel"},
                         {"preamp_volume", "master_a"}},
                        {{{"channel", 0.0f}},
                         {"preamp_volume", "treble", "middle", "bass", "presence", "master_a"},
                         {"gain", "master_b"}}};
            }
    };

    /// @brief The whole preamplifier solved at once from the schematic's parts, ideal op-amps and
    /// the 12AX7's small-signal model.
    /// @see modules/foundation/circuits/README.md, "Schematic gains"
    const std::vector<TestSupport::SchematicGains> K_SCHEMATIC_GAINS{
        {"A", {{"channel", 0.0f}}, {-8.79, -3.30, -2.00, 7.11, 12.61}},
        {"A, Preamp Volume full",
         {{"channel", 0.0f}, {"preamp_volume", 1.0f}},
         {10.71, 18.61, 22.00, 26.15, 26.50}},
        {"B", {}, {10.85, 16.49, 22.19, 25.84, 20.94}},
        {"B, Gain at a tenth", {{"gain", 0.1f}}, {-10.17, -4.52, 1.34, 6.22, 3.92}},
        {"B, Bass closed and Treble full",
         {{"bass", 0.0f}, {"treble", 1.0f}},
         {2.64, 12.92, 25.52, 29.83, 25.19}}};
} // namespace

INSTANTIATE_TYPED_TEST_SUITE_P(JMC90, Small_AmplifierContract, Jmc90UnderTest);
INSTANTIATE_TYPED_TEST_SUITE_P(JMC90, Medium_AmplifierContract, Jmc90UnderTest);

TEST(Small_Jmc90, ThePanelListsItsControlsInTheOrderPresetsHold)
{
    EXPECT_EQ(TestSupport::parameter_ids(Jmc90UnderTest::descriptor()),
              (std::vector<std::string>{"channel", "preamp_volume", "gain", "treble", "middle",
                                        "bass", "presence", "master_a", "master_b", "power",
                                        "input_trim", "output"}));
}

TEST(Medium_Jmc90, BothChannelsAmplifyWhatTheirSchematicGives)
{
    TestSupport::expect_schematic_gains(TestSupport::AmplifierBench(Jmc90UnderTest::descriptor()),
                                        K_SCHEMATIC_GAINS);
}

TEST(Medium_Jmc90, ChannelAIsCleanerThanChannelB)
{
    const TestSupport::AmplifierBench bench(Jmc90UnderTest::descriptor());

    EXPECT_LT(TestSupport::distortion_percent(bench, {{"channel", 0.0f}}, 0.05f),
              TestSupport::distortion_percent(bench, {{"channel", 1.0f}}, 0.05f));
}

TEST(Medium_Jmc90, LowPowerIsQuieterThanHigh)
{
    const TestSupport::AmplifierBench bench(Jmc90UnderTest::descriptor());
    const std::vector<float> stimulus = TestSupport::three_tones(80, 0.5f);

    EXPECT_LT(TestSupport::rms_from(bench.render({{"power", 1.0f}}, stimulus), 10240),
              TestSupport::rms_from(bench.render({{"power", 0.0f}}, stimulus), 10240));
}
