/**************************************************************************/
/* test_gear_bench.cpp                                                    */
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
 * @file test_gear_bench.cpp
 * @brief Tests how a program is put into a socket and run there.
 * @author Mustafa Garip
 */

#include <array>
#include <cmath>
#include <limits>
#include <memory>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/circuits/amplifier/gear_bench.hpp>

#include "support/in_memory_program.hpp"

namespace
{
    using SushiDSP::GearBench;
    using SushiDSP::GearModification;
    using SushiDSP::GearProgram;
    using SushiDSP::PanelStage;
    using SushiDSP::PanelValues;

    /// @brief A panel of two controls.
    constexpr std::array<SushiDSP::ParameterDescriptor, 2> K_PANEL{{
        {"bass", "Bass", 0.0f, 1.0f, 0.5f, SushiDSP::ParamKind::Linear, ""},
        {"gain", "Gain", 0.0f, 10.0f, 5.0f, SushiDSP::ParamKind::Linear, ""},
    }};

    /// @brief Opens a bench with one program in the socket "channel".
    struct OpenBench
    {
            explicit OpenBench(std::shared_ptr<const GearProgram> program)
                : modification{{}, {{"channel", std::move(program)}}},
                  bench(modification, 48000.0, 8, {K_PANEL.data(), K_PANEL.size()})
            {
            }

            /// @brief Takes the stage out of a socket.
            std::unique_ptr<PanelStage> stage(const char* socket,
                                              const SushiDSP::ProgramLevels& levels = {1.0f, 1.0f})
            {
                return bench.program({socket, "Channel", false}, levels);
            }

            GearModification modification; ///< What the bench reads.
            GearBench bench;               ///< The bench.
    };

    /// @brief Runs one block of 0.5 through a stage under a panel of bass 0.25 and gain 7.
    std::vector<float> played(PanelStage& stage)
    {
        const std::array<float, 2> panel{0.25f, 7.0f};
        std::vector<float> block(8, 0.5f);
        stage.apply_knobs(PanelValues(panel.data()));
        stage.process(block.data(), block.data(), 8);
        return block;
    }
} // namespace

TEST(Small_GearBench, AnEmptySocketGivesNothingAndIsNoted)
{
    OpenBench open(TestSupport::scaling_program(1.0f));

    EXPECT_EQ(open.stage("send"), nullptr);
    ASSERT_EQ(open.bench.sockets().size(), 1u);
    EXPECT_EQ(open.bench.sockets()[0].id, "send");
}

TEST(Small_GearBench, ASocketAskedForTwiceIsNotedOnce)
{
    OpenBench open(TestSupport::scaling_program(1.0f));
    static_cast<void>(open.stage("channel"));
    static_cast<void>(open.stage("channel"));

    EXPECT_EQ(open.bench.sockets().size(), 1u);
}

TEST(Small_GearBench, AProgramsKnobFollowsThePanelsOfTheSameName)
{
    OpenBench open(TestSupport::knob_program({"gain", "Gain", "", 0.0f, 10.0f, 1.0f}));

    EXPECT_EQ(played(*open.stage("channel")), std::vector<float>(8, 7.0f));
}

TEST(Small_GearBench, AKnobThePanelLacksStaysAtItsDefault)
{
    OpenBench open(TestSupport::knob_program({"grit", "Grit", "", 0.0f, 10.0f, 3.0f}));

    EXPECT_EQ(played(*open.stage("channel")), std::vector<float>(8, 3.0f));
}

TEST(Small_GearBench, AProgramHearsAndReturnsItsOwnUnits)
{
    // 0.5 over 5 is 0.1 to the program, which doubles it; 0.2 of 100 is 20.
    OpenBench open(TestSupport::scaling_program(2.0f));
    const std::vector<float> output = played(*open.stage("channel", {5.0f, 100.0f}));

    EXPECT_FLOAT_EQ(output.front(), 20.0f);
}

TEST(Small_GearBench, AProgramThatBreaksOffIsSilentAndReported)
{
    OpenBench open(TestSupport::writing_program(1.0f, false));
    const std::unique_ptr<PanelStage> stage = open.stage("channel");
    EXPECT_FALSE(open.bench.stopped()->load());

    EXPECT_EQ(played(*stage), std::vector<float>(8, 0.0f));
    EXPECT_TRUE(open.bench.stopped()->load());
}

TEST(Small_GearBench, AProgramThatHandsOutNoNumberIsStopped)
{
    OpenBench open(TestSupport::writing_program(std::numeric_limits<float>::quiet_NaN(), true));
    const std::unique_ptr<PanelStage> stage = open.stage("channel");

    EXPECT_EQ(played(*stage), std::vector<float>(8, 0.0f));
    EXPECT_TRUE(open.bench.stopped()->load());
}
