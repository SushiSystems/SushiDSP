/**************************************************************************/
/* test_loading.cpp                                                       */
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
 * @file test_loading.cpp
 * @brief Tests which modules are taken and what is read out of them.
 * @author Mustafa Garip
 */

#include <memory>
#include <string>

#include <gtest/gtest.h>

#include <SushiDSP/session/gear_runtime/program_runtime.hpp>

#include "session/gear_runtime/module_text.hpp"

namespace
{
    using TestSupport::ModuleText;

    /// @brief Returns the default program with one piece in another's place.
    ModuleText with(std::string ModuleText::* piece, std::string text)
    {
        ModuleText module;
        module.*piece = std::move(text);
        return module;
    }

    /// @brief Holds a module that is refused and a piece of the reason.
    struct Refused
    {
            const char* name;    ///< Names the case.
            ModuleText module;   ///< Holds the module.
            const char* because; ///< Holds what the reason says.
    };

    /// @brief Prints a case by its name.
    std::string name_of(const testing::TestParamInfo<Refused>& refused)
    {
        return refused.param.name;
    }

    class Medium_ProgramRuntimeRefusal : public testing::TestWithParam<Refused>
    {
    };
} // namespace

TEST(Small_ProgramRuntime, EveryRigSharesOneLoader)
{
    EXPECT_EQ(&SushiDSP::program_runtime(), &SushiDSP::program_runtime());
}

TEST(Medium_ProgramRuntime, BytesThatAreNoModuleAreRefusedWithAReason)
{
    std::string reason;

    EXPECT_EQ(SushiDSP::program_runtime().load("no module", reason), nullptr);

    EXPECT_NE(reason.find("no WebAssembly module"), std::string::npos) << reason;
}

TEST(Medium_ProgramRuntime, TheKnobIsReadAsTheModuleTellsIt)
{
    std::string reason;
    const std::shared_ptr<const SushiDSP::GearProgram> program =
        SushiDSP::program_runtime().load(ModuleText().compiled(), reason);
    ASSERT_NE(program, nullptr) << reason;
    ASSERT_EQ(program->knobs().size(), 1u);

    const SushiDSP::ProgramKnob& knob = program->knobs().front();

    EXPECT_EQ(knob.id, "gain");
    EXPECT_EQ(knob.label, "Gain");
    EXPECT_EQ(knob.unit, "dB");
    EXPECT_EQ(knob.lowest, 0.0f);
    EXPECT_EQ(knob.highest, 10.0f);
    EXPECT_EQ(knob.default_value, 2.0f);
}

TEST(Medium_ProgramRuntime, TheRateItWantsIsReadFromTheModule)
{
    std::string reason;
    const std::shared_ptr<const SushiDSP::GearProgram> program = SushiDSP::program_runtime().load(
        with(&ModuleText::oversampling, "i32.const 8").compiled(), reason);
    ASSERT_NE(program, nullptr) << reason;

    EXPECT_EQ(program->oversampling(), 8u);
}

TEST_P(Medium_ProgramRuntimeRefusal, NamesWhatIsWrong)
{
    std::string reason;

    EXPECT_EQ(SushiDSP::program_runtime().load(GetParam().module.compiled(), reason), nullptr);

    EXPECT_NE(reason.find(GetParam().because), std::string::npos) << reason;
}

INSTANTIATE_TEST_SUITE_P(
    Modules, Medium_ProgramRuntimeRefusal,
    testing::Values(
        Refused{"AnImport", with(&ModuleText::imports, "(import \"env\" \"clock\" (func))"),
                "env.clock"},
        Refused{"AnotherVersion", with(&ModuleText::abi, "i32.const 2"), "version 2"},
        Refused{"AMissingFunction", with(&ModuleText::reset, ""), "sushidsp_reset"},
        Refused{"AFunctionOfAnotherShape",
                with(&ModuleText::reset, "(func (export \"sushidsp_reset\") (param i32))"),
                "sushidsp_reset"},
        Refused{"AHiddenMemory", with(&ModuleText::memory, "(memory 1)"), "memory"},
        Refused{"TooMuchMemory", with(&ModuleText::memory, "(memory (export \"memory\") 1025)"),
                "did not start"},
        Refused{"AnotherRate", with(&ModuleText::oversampling, "i32.const 3"), "3 times"},
        Refused{"TooManyKnobs", with(&ModuleText::knob_count, "i32.const 65"), "65 knobs"},
        Refused{"TwoKnobsOfOneName", with(&ModuleText::knob_count, "i32.const 2"), "another, gain"},
        Refused{"AnIdWithASpace", with(&ModuleText::id, "my gain"), "snake_case"},
        Refused{"ALabelOfTwoLines", with(&ModuleText::label, "Ga\\0ain"), "does not fit"},
        Refused{"ALabelTooLong", with(&ModuleText::label, std::string(33, 'G')), "does not fit"},
        Refused{"AStartOutsideTheRange", with(&ModuleText::start, "11"), "out of order"},
        Refused{"AStartThatIsNoNumber", with(&ModuleText::start, "nan"), "out of order"},
        Refused{"AnAnswerThatBreaksOff", with(&ModuleText::knob_count, "unreachable"),
                "broke off"}),
    name_of);
