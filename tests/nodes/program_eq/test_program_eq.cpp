/**************************************************************************/
/* test_program_eq.cpp                                                    */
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
 * @file test_program_eq.cpp
 * @brief Checks that the unit passes a signal, turns its switches smoothly and never allocates.
 * @author Mustafa Garip & Sushi Systems
 */

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/allocation_trap/allocation_trap.hpp>
#include <SushiDSP/foundation/signal_measure/render.hpp>
#include <SushiDSP/nodes/program_eq/program_eq.hpp>

namespace
{
    constexpr double K_RATE = 48000.0;
    constexpr std::uint32_t K_BLOCK = 64;

    /// @brief Runs one block of a constant level through a prepared unit.
    std::vector<float> run_block(SushiDSP::ProgramEq& unit, float level)
    {
        const std::vector<float> input(K_BLOCK, level);
        std::vector<float> output(K_BLOCK);
        const float* inputs[1] = {input.data()};
        float* outputs[1] = {output.data()};
        SushiDSP::ProcessContext context{outputs, inputs, K_BLOCK, 0.0};
        unit.process(context);
        return output;
    }

    /// @brief Runs blocks of a constant level and returns them end to end.
    std::vector<float> run_blocks(SushiDSP::ProgramEq& unit, float level, int blocks)
    {
        std::vector<float> all;
        for (int block = 0; block < blocks; ++block)
        {
            const std::vector<float> output = run_block(unit, level);
            all.insert(all.end(), output.begin(), output.end());
        }
        return all;
    }

    /// @brief Returns the largest step from one sample to the next.
    float largest_step(const std::vector<float>& signal)
    {
        float largest = 0.0f;
        for (std::size_t sample = 1; sample < signal.size(); ++sample)
        {
            largest = std::max(largest, std::fabs(signal[sample] - signal[sample - 1]));
        }
        return largest;
    }

    /// @brief Turns every control of a unit to a place that moves with the block's number.
    void turn_everything(SushiDSP::ProgramEq& unit, int block)
    {
        const float turn = 0.01f * static_cast<float>(block % 100);
        for (const char* id : {"low_boost", "low_cut", "high_boost", "bandwidth", "high_cut"})
        {
            unit.set_parameter_for_control_thread(id, turn);
        }
        unit.set_parameter_for_control_thread("low_frequency", static_cast<float>(block % 4));
        unit.set_parameter_for_control_thread("high_frequency", static_cast<float>(block % 7));
        unit.set_parameter_for_control_thread("high_cut_frequency", static_cast<float>(block % 3));
    }
} // namespace

TEST(Small_ProgramEq, AFreshUnitHandsASampleThroughAtOnce)
{
    SushiDSP::ProgramEq unit;
    std::vector<float> impulse(K_BLOCK, 0.0f);
    impulse[0] = 1.0f;

    const std::vector<float> output = SushiDSP::measure::render(unit, impulse, K_RATE, K_BLOCK);

    // The tracks' one-ohm ends move the flat gain by less than 0.4 %.
    EXPECT_NEAR(output[0], 1.0f, 0.004f);
    EXPECT_EQ(unit.latency_samples(), 0u);
}

TEST(Small_ProgramEq, TheOutputControlSetsTheLevel)
{
    SushiDSP::ProgramEq unit;
    unit.set_parameter_for_control_thread("output", -20.0f);
    unit.prepare({K_RATE, K_BLOCK, 1});

    // -20 dB is a gain of 0.1.
    EXPECT_NEAR(run_block(unit, 1.0f).back(), 0.1f, 0.0004f);
}

TEST(Small_ProgramEq, ATurnedSwitchIsHeardWithoutAStep)
{
    SushiDSP::ProgramEq unit;
    unit.set_parameter_for_control_thread("low_boost", 1.0f);
    unit.prepare({K_RATE, K_BLOCK, 1});
    std::vector<float> heard = run_blocks(unit, 1.0f, 100);

    unit.set_parameter_for_control_thread("low_frequency", 3.0f);
    heard = run_blocks(unit, 1.0f, 40);

    // A network at rest starts at a gain of 1, so a hard switch would step from 5.76 by 4.76.
    EXPECT_LT(largest_step(heard), 0.01f * 4.76f);
}

TEST(Small_ProgramEq, AControlOutOfItsRangeIsSetToTheRangesEnd)
{
    SushiDSP::ProgramEq unit;

    unit.set_parameter_for_control_thread("high_boost", 7.0f);

    EXPECT_EQ(unit.get_parameter("high_boost"), 1.0f);
}

TEST(Medium_ProgramEq, ProcessPerformsNoHeapAllocation)
{
    SushiDSP::ProgramEq unit;
    unit.prepare({K_RATE, K_BLOCK, 1});
    const std::vector<float> input =
        SushiDSP::measure::sine_stimulus(220.0, K_RATE, K_BLOCK, 0.3f);
    std::vector<float> output(K_BLOCK);
    const float* inputs[1] = {input.data()};
    float* outputs[1] = {output.data()};
    SushiDSP::ProcessContext context{outputs, inputs, K_BLOCK, 0.0};

    SushiDSP::test::AllocationTrap trap;
    trap.arm();
    for (int block = 0; block < 1000; ++block)
    {
        turn_everything(unit, block);
        unit.process(context);
    }
    trap.disarm();

    EXPECT_EQ(trap.count(), 0);
}
