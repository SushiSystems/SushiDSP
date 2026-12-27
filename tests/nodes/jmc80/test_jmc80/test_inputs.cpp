/**************************************************************************/
/* test_inputs.cpp                                                        */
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
 * @file test_inputs.cpp
 * @brief Tests the two inputs of the Jmc80 node.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include <SushiDSP/nodes/jmc80/jmc80.hpp>

#include "support/amplifier_bench.hpp"
#include "support/amplifier_contract.hpp"

namespace
{
    /// @brief Holds the JMC 80 for the checks every amplifier keeps.
    struct Jmc80UnderTest
    {
            /// @brief Returns the descriptor.
            static const SushiDSP::NodeDescriptor& descriptor()
            {
                return SushiDSP::jmc80_descriptor();
            }

            /// @brief Returns both inputs.
            static std::vector<TestSupport::Voice> voices()
            {
                return {{"High", {}}, {"Low", {{"input", 1.0f}}}};
            }

            /// @brief Returns which controls work on which input.
            static std::vector<TestSupport::WorkingControls> controls()
            {
                return {{{},
                         {"preamp", "master", "bass", "middle", "treble", "presence", "input_trim",
                          "output", "input"},
                         {}},
                        {{{"input", 1.0f}},
                         {"preamp", "master", "bass", "middle", "treble", "presence"},
                         {}}};
            }
    };
} // namespace

INSTANTIATE_TYPED_TEST_SUITE_P(Jmc80, Small_AmplifierContract, Jmc80UnderTest);
INSTANTIATE_TYPED_TEST_SUITE_P(Jmc80, Medium_AmplifierContract, Jmc80UnderTest);

TEST(Small_Jmc80, ThePanelListsItsControlsInTheOrderPresetsHold)
{
    EXPECT_EQ(TestSupport::parameter_ids(Jmc80UnderTest::descriptor()),
              (std::vector<std::string>{"preamp", "master", "bass", "middle", "treble", "presence",
                                        "input_trim", "output", "input"}));
}

TEST(Medium_Jmc80, TheLowInputHasLessGainThanTheHighOne)
{
    // The low input skips V1a, whose mid-band gain is over 30 dB.
    const TestSupport::AmplifierBench bench(Jmc80UnderTest::descriptor());

    EXPECT_LT(TestSupport::send_gains_db(bench, {{"input", 1.0f}})[2],
              TestSupport::send_gains_db(bench, {{"input", 0.0f}})[2] - 10.0);
}
