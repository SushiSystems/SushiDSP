/**************************************************************************/
/* test_blank_gear.cpp                                                    */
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
 * @file test_blank_gear.cpp
 * @brief Tests the numbered knobs and the delay of gear without a stock circuit.
 * @author Mustafa Garip
 */

#include <gtest/gtest.h>

#include <SushiDSP/nodes/blank_gear/blank_pedal.hpp>

#include "scaled_sine.hpp"
#include "support/in_memory_program.hpp"

namespace
{
    using SushiDSP::BlankPedal;
} // namespace

TEST(Small_BlankGear, AKnobStartsWhereItsProgramWantsIt)
{
    BlankPedal pedal;
    pedal.modify(
        {{}, {{"pedal", TestSupport::knob_program({"tilt", "Tilt", "dB", -10.0f, 10.0f, 5.0f})}}});

    EXPECT_FLOAT_EQ(pedal.get_parameter("knob_1"), 0.75f);
    EXPECT_FLOAT_EQ(TestSupport::played_sine(pedal).back(), 5.0f);
}

TEST(Small_BlankGear, ATurnedKnobReachesTheProgramInItsOwnUnits)
{
    BlankPedal pedal;
    pedal.modify(
        {{}, {{"pedal", TestSupport::knob_program({"tilt", "Tilt", "dB", -10.0f, 10.0f, 5.0f})}}});
    pedal.set_parameter_for_control_thread("knob_1", 0.0f);

    EXPECT_FLOAT_EQ(TestSupport::played_sine(pedal).back(), -10.0f);
}

TEST(Small_BlankGear, AProgramThatAsksForAHigherRateDelaysThePedal)
{
    BlankPedal slow, raised;
    raised.modify({{}, {{"pedal", TestSupport::scaling_program(1.0f, 4)}}});
    slow.prepare({TestSupport::K_SINE_RATE, TestSupport::K_SINE_BLOCK, 1});
    raised.prepare({TestSupport::K_SINE_RATE, TestSupport::K_SINE_BLOCK, 1});

    EXPECT_EQ(slow.latency_samples(), 0u);
    EXPECT_GT(raised.latency_samples(), 0u);
}
