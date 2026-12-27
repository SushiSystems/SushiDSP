/**************************************************************************/
/* test_playing.cpp                                                       */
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
 * @file test_playing.cpp
 * @brief Tests what a copy of a module does with the samples it is given.
 * @author Mustafa Garip
 */

#include <algorithm>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/session/gear_runtime/program_runtime.hpp>

#include "session/gear_runtime/module_text.hpp"

namespace
{
    using TestSupport::ModuleText;

    constexpr double K_RATE = 192000.0;
    constexpr std::uint32_t K_BLOCK = 256;

    /// @brief Returns a running copy of a module, or nullptr.
    std::unique_ptr<SushiDSP::RunningProgram> started(const ModuleText& module)
    {
        std::string reason;
        const std::shared_ptr<const SushiDSP::GearProgram> program =
            SushiDSP::program_runtime().load(module.compiled(), reason);
        return program == nullptr ? nullptr : program->start(K_RATE, K_BLOCK);
    }

    /// @brief Returns a module that renders with another body.
    ModuleText rendering(std::string body)
    {
        ModuleText module;
        module.process = std::move(body);
        return module;
    }

    /// @brief Returns samples that rise by one.
    std::vector<float> ramp(std::size_t samples)
    {
        std::vector<float> rising(samples);
        for (std::size_t sample = 0; sample < samples; ++sample)
        {
            rising[sample] = static_cast<float>(sample);
        }
        return rising;
    }

    /// @brief Returns samples multiplied by a gain.
    std::vector<float> times(std::vector<float> samples, float gain)
    {
        std::transform(samples.begin(), samples.end(), samples.begin(),
                       [gain](float sample)
                       {
                           return gain * sample;
                       });
        return samples;
    }
} // namespace

TEST(Medium_ProgramRuntime, EverySampleGoesThroughTheProgram)
{
    const std::unique_ptr<SushiDSP::RunningProgram> program = started(ModuleText());
    ASSERT_NE(program, nullptr);
    const std::vector<float> input = ramp(K_BLOCK);
    std::vector<float> output(K_BLOCK);
    program->set_knob(0, 3.0f);

    EXPECT_TRUE(program->process(input.data(), output.data(), K_BLOCK));

    EXPECT_EQ(output, times(input, 3.0f));
}

TEST(Medium_ProgramRuntime, ABlockIsRenderedInPlace)
{
    const std::unique_ptr<SushiDSP::RunningProgram> program = started(ModuleText());
    ASSERT_NE(program, nullptr);
    std::vector<float> block = ramp(K_BLOCK);
    program->set_knob(0, 3.0f);

    EXPECT_TRUE(program->process(block.data(), block.data(), K_BLOCK));

    EXPECT_EQ(block, times(ramp(K_BLOCK), 3.0f));
}

TEST(Medium_ProgramRuntime, ABlockLongerThanTheProgramsOwnIsRenderedWhole)
{
    constexpr std::uint32_t K_LONG = 10000;
    const std::unique_ptr<SushiDSP::RunningProgram> program = started(ModuleText());
    ASSERT_NE(program, nullptr);
    std::vector<float> block = ramp(K_LONG);
    program->set_knob(0, 2.0f);

    EXPECT_TRUE(program->process(block.data(), block.data(), K_LONG));

    EXPECT_EQ(block, times(ramp(K_LONG), 2.0f));
}

TEST(Medium_ProgramRuntime, TwoCopiesShareNoKnob)
{
    const std::unique_ptr<SushiDSP::RunningProgram> first = started(ModuleText());
    const std::unique_ptr<SushiDSP::RunningProgram> second = started(ModuleText());
    ASSERT_NE(first, nullptr);
    ASSERT_NE(second, nullptr);
    first->set_knob(0, 3.0f);
    second->set_knob(0, 5.0f);
    float sample = 1.0f;

    EXPECT_TRUE(first->process(&sample, &sample, 1));

    EXPECT_EQ(sample, 3.0f);
}

TEST(Medium_ProgramRuntime, AResetForgetsWhatWasHeard)
{
    ModuleText module = rendering("i32.const 1024 i32.const 1024 f32.load global.get $heard f32.add"
                                  " global.set $heard global.get $heard f32.store");
    module.reset = "(func (export \"sushidsp_reset\") f32.const 0 global.set $heard)";
    const std::unique_ptr<SushiDSP::RunningProgram> program = started(module);
    ASSERT_NE(program, nullptr);
    float first = 1.0f;
    ASSERT_TRUE(program->process(&first, &first, 1));
    program->reset();
    float after = 1.0f;

    EXPECT_TRUE(program->process(&after, &after, 1));

    EXPECT_EQ(after, 1.0f);
}

TEST(Medium_ProgramRuntime, TheProgramHearsTheRateItRunsAt)
{
    const std::unique_ptr<SushiDSP::RunningProgram> program =
        started(rendering("i32.const 1024 global.get $rate f32.demote_f64 f32.store"));
    ASSERT_NE(program, nullptr);
    float sample = 0.0f;

    EXPECT_TRUE(program->process(&sample, &sample, 1));

    EXPECT_EQ(sample, 192000.0f);
}

TEST(Medium_ProgramRuntime, AProgramWithoutABlockDoesNotStart)
{
    ModuleText module;
    module.prepare = "i32.const 0";

    EXPECT_EQ(started(module), nullptr);
}

TEST(Medium_ProgramRuntime, ABlockThatReachesOutOfTheMemoryDoesNotStart)
{
    ModuleText module;
    module.prepare = "i32.const 65000";

    EXPECT_EQ(started(module), nullptr);
}
