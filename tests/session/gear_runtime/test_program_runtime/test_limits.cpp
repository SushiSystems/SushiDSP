/**************************************************************************/
/* test_limits.cpp                                                        */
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
 * @file test_limits.cpp
 * @brief Tests what a program is kept from while it plays.
 * @author Mustafa Garip
 */

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/allocation_trap/allocation_trap.hpp>
#include <SushiDSP/session/gear_runtime/program_runtime.hpp>

#include "session/gear_runtime/module_text.hpp"

namespace
{
    using TestSupport::ModuleText;

    /// @brief Returns a running copy of a module that renders with a body, or nullptr.
    std::unique_ptr<SushiDSP::RunningProgram> rendering(std::string body)
    {
        ModuleText module;
        module.process = std::move(body);
        std::string reason;
        const std::shared_ptr<const SushiDSP::GearProgram> program =
            SushiDSP::program_runtime().load(module.compiled(), reason);
        return program == nullptr ? nullptr : program->start(48000.0, 256);
    }

    /// @brief Tells whether a program renders a sample.
    bool renders(SushiDSP::RunningProgram& program, float sample)
    {
        return program.process(&sample, &sample, 1);
    }

    /// @brief Holds a body that breaks off.
    struct Fault
    {
            const char* name; ///< Names the case.
            const char* body; ///< Holds what the program does instead of rendering.
    };

    /// @brief Prints a case by its name.
    std::string name_of(const testing::TestParamInfo<Fault>& fault)
    {
        return fault.param.name;
    }

    class Medium_ProgramRuntimeFault : public testing::TestWithParam<Fault>
    {
    };
} // namespace

TEST_P(Medium_ProgramRuntimeFault, StopsTheProgram)
{
    const std::unique_ptr<SushiDSP::RunningProgram> program = rendering(GetParam().body);
    ASSERT_NE(program, nullptr);

    EXPECT_FALSE(renders(*program, 0.0f));
}

INSTANTIATE_TEST_SUITE_P(
    Bodies, Medium_ProgramRuntimeFault,
    testing::Values(Fault{"AnEndlessLoop", "loop $on br $on end"},
                    Fault{"AnEndlessRecursion", "local.get $samples call $process"},
                    Fault{"AReadOutsideTheMemory", "i32.const 65536 i32.load drop"},
                    Fault{"AWriteFarOutsideTheMemory", "i32.const -4 i32.const 1 i32.store"},
                    Fault{"ADivisionByZero", "i32.const 1 i32.const 0 i32.div_s drop"}),
    name_of);

TEST(Medium_ProgramRuntime, AProgramThatBrokeOffStaysStopped)
{
    const std::unique_ptr<SushiDSP::RunningProgram> program =
        rendering("i32.const 1024 f32.load f32.const 0.5 f32.gt if unreachable end");
    ASSERT_NE(program, nullptr);
    ASSERT_TRUE(renders(*program, 0.0f));
    ASSERT_FALSE(renders(*program, 1.0f));

    EXPECT_FALSE(renders(*program, 0.0f));
}

TEST(Medium_ProgramRuntime, TheMemoryGrowsNoMoreOnceItPlays)
{
    const std::unique_ptr<SushiDSP::RunningProgram> program =
        rendering("i32.const 1024 i32.const 1 memory.grow f32.convert_i32_s f32.store");
    ASSERT_NE(program, nullptr);
    float pages_before = 0.0f;

    EXPECT_TRUE(program->process(&pages_before, &pages_before, 1));

    EXPECT_EQ(pages_before, -1.0f);
}

TEST(Medium_ProgramRuntime, RenderingPerformsNoHeapAllocation)
{
    const std::unique_ptr<SushiDSP::RunningProgram> program =
        rendering("local.get $samples call $multiply");
    ASSERT_NE(program, nullptr);
    std::vector<float> block(256, 0.5f);
    SushiDSP::test::AllocationTrap trap;

    trap.arm();
    program->set_knob(0, 3.0f);
    const bool rendered = program->process(block.data(), block.data(), 256);
    program->reset();
    trap.disarm();

    EXPECT_TRUE(rendered);
    EXPECT_EQ(trap.count(), 0);
}
