/**************************************************************************/
/* test_program_loader.cpp                                                */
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
 * @file test_program_loader.cpp
 * @brief Tests what turns the code in a design into programs.
 * @author Mustafa Garip
 */

#include <memory>
#include <string>

#include <gtest/gtest.h>

#include <SushiDSP/session/gear_package/program_loader.hpp>

#include "support/in_memory_program_loader.hpp"

namespace
{
    /// @brief Returns a design with one program in the socket "send".
    SushiDSP::GearDesign design_with(const std::string& module)
    {
        SushiDSP::GearDesign design;
        design.parts = {{"v1a.tube", 1.0f}};
        design.programs["send"] = {"mine.wasm", std::make_shared<const std::string>(module)};
        return design;
    }
} // namespace

TEST(Small_ProgramLoader, APlayedProgramIsLoadedOnce)
{
    TestSupport::InMemoryProgramLoader source;
    source.add("half", TestSupport::scaling_program(0.5f));
    SushiDSP::CachingProgramLoader loader(source);
    std::string reason;

    const auto first = loader.load("half", reason);
    const auto second = loader.load("half", reason);

    EXPECT_EQ(first, second);
    EXPECT_EQ(source.loads(), 1u);
}

TEST(Small_ProgramLoader, ADesignsPartsAndProgramsReachTheNode)
{
    TestSupport::InMemoryProgramLoader loader;
    loader.add("half", TestSupport::scaling_program(0.5f));
    std::string reason;

    const SushiDSP::GearModification modification =
        SushiDSP::modification_of(design_with("half"), loader, reason);

    EXPECT_EQ(modification.parts, design_with("half").parts);
    EXPECT_NE(modification.programs.at("send"), nullptr);
    EXPECT_EQ(reason, "");
}

TEST(Small_ProgramLoader, ARefusedProgramLeavesItsSocketAndSaysWhy)
{
    TestSupport::InMemoryProgramLoader loader;
    std::string reason;

    const SushiDSP::GearModification modification =
        SushiDSP::modification_of(design_with("unknown"), loader, reason);

    EXPECT_TRUE(modification.programs.empty());
    EXPECT_NE(reason.find("mine.wasm"), std::string::npos);
    EXPECT_NE(reason.find("send"), std::string::npos);
}
