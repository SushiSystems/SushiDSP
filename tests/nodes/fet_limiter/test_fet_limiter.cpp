/**************************************************************************/
/* test_fet_limiter.cpp                                                   */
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
 * @file test_fet_limiter.cpp
 * @brief Checks what the unit does to a quiet and a loud signal, and that it never allocates.
 * @author Mustafa Garip & Sushi Systems
 */

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/allocation_trap/allocation_trap.hpp>
#include <SushiDSP/foundation/signal_measure/render.hpp>
#include <SushiDSP/nodes/fet_limiter/fet_limiter.hpp>

namespace
{
    constexpr double K_RATE = 48000.0;
    constexpr std::uint32_t K_BLOCK = 256;

    /// @brief Returns the level a unit plays a 1 kHz tone at once it has settled: the peak of the
    /// sine, from the power of twenty whole periods, in decibels.
    double settled_level_db(SushiDSP::FetLimiter& unit, float amplitude)
    {
        const std::vector<float> output = SushiDSP::measure::render(
            unit, SushiDSP::measure::sine_stimulus(1000.0, K_RATE, 9600, amplitude), K_RATE,
            K_BLOCK);
        const double power = std::inner_product(output.end() - 960, output.end(),
                                                output.end() - 960, 0.0);
        return 10.0 * std::log10(2.0 * power / 960.0);
    }

    /// @brief Turns every control of a unit to a place that moves with the block's number.
    void turn_everything(SushiDSP::FetLimiter& unit, int block)
    {
        const auto step = static_cast<float>(block % 40);
        unit.set_parameter_for_control_thread("input", step);
        unit.set_parameter_for_control_thread("attack", 20.0f + 10.0f * step);
        unit.set_parameter_for_control_thread("release", 50.0f + 20.0f * step);
        unit.set_parameter_for_control_thread("ratio", static_cast<float>(block % 4));
        unit.set_parameter_for_control_thread("output", -0.5f * step);
    }
} // namespace

TEST(Small_FetLimiter, AToneUnderTheThresholdKeepsItsLevel)
{
    SushiDSP::FetLimiter unit;

    // The oversampler's passband ripple is under 0.001 dB in each direction.
    EXPECT_NEAR(settled_level_db(unit, 0.05f), 20.0 * std::log10(0.05), 0.01);
}

TEST(Small_FetLimiter, TheUnitReportsTheDelayItsOversamplerAdds)
{
    SushiDSP::FetLimiter unit;
    std::vector<float> impulse(K_BLOCK, 0.0f);
    impulse[0] = 0.05f;

    const std::vector<float> output = SushiDSP::measure::render(unit, impulse, K_RATE, K_BLOCK);

    const auto loudest = std::max_element(output.begin(), output.end()) - output.begin();
    EXPECT_EQ(static_cast<std::uint32_t>(loudest), unit.latency_samples());
}

TEST(Small_FetLimiter, TheInputControlWorksTheLimiterHarder)
{
    SushiDSP::FetLimiter gentle;
    SushiDSP::FetLimiter hard;
    hard.set_parameter_for_control_thread("input", 20.0f);

    const double raised = settled_level_db(hard, 0.2f) - settled_level_db(gentle, 0.2f);

    // Twenty decibels more at the input leave as fewer than ten.
    EXPECT_GT(raised, 0.0);
    EXPECT_LT(raised, 10.0);
}

TEST(Small_FetLimiter, TheOutputControlSetsTheLevelAfterTheLimiter)
{
    SushiDSP::FetLimiter plain;
    SushiDSP::FetLimiter lowered;
    lowered.set_parameter_for_control_thread("output", -12.0f);

    EXPECT_NEAR(settled_level_db(lowered, 0.5f) - settled_level_db(plain, 0.5f), -12.0, 0.001);
}

TEST(Small_FetLimiter, AControlOutOfItsRangeIsSetToTheRangesEnd)
{
    SushiDSP::FetLimiter unit;

    unit.set_parameter_for_control_thread("attack", 5000.0f);

    EXPECT_EQ(unit.get_parameter("attack"), 800.0f);
}

TEST(Medium_FetLimiter, ProcessPerformsNoHeapAllocation)
{
    SushiDSP::FetLimiter unit;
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
