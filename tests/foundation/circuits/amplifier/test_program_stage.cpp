/**************************************************************************/
/* test_program_stage.cpp                                                 */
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
 * @file test_program_stage.cpp
 * @brief Tests how a program starts and stops in the place of an amplifier's part.
 * @author Mustafa Garip
 */

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <memory>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/circuits/amplifier/program_stage.hpp>

#include "support/in_memory_program.hpp"

namespace
{
    using SushiDSP::GearProgram;
    using SushiDSP::ProgramStage;

    /// @brief A program that refuses every rate.
    class RefusingProgram final : public GearProgram
    {
        public:
            const std::vector<SushiDSP::ProgramKnob>& knobs() const override
            {
                return knobs_;
            }

            std::uint32_t oversampling() const override
            {
                return 1;
            }

            std::unique_ptr<SushiDSP::RunningProgram> start(double, std::uint32_t) const override
            {
                return nullptr;
            }

        private:
            std::vector<SushiDSP::ProgramKnob> knobs_;
    };

    /// @brief Returns a program that writes ones and breaks off in its second block only.
    std::shared_ptr<const GearProgram> stumbling_program()
    {
        auto blocks = std::make_shared<int>(0);
        return std::make_shared<TestSupport::InMemoryProgram>(
            std::vector<SushiDSP::ProgramKnob>{},
            [blocks](const std::vector<float>&, float* block, std::uint32_t samples)
            {
                std::fill_n(block, samples, 1.0f);
                return ++*blocks != 2;
            });
    }

    /// @brief Holds the flag a stage without a panel sets.
    class Small_ProgramStage : public ::testing::Test
    {
        protected:
            /// @brief Puts a program into a stage of units of one.
            ProgramStage stage_of(const GearProgram& program)
            {
                return ProgramStage(program, 48000.0, 4, {nullptr, 0}, {1.0f, 1.0f}, stopped_);
            }

            /// @brief Returns the first sample of a silent block.
            static float played(ProgramStage& stage)
            {
                std::vector<float> block(4, 0.0f);
                stage.process(block.data(), block.data(), 4);
                return block[0];
            }

            std::shared_ptr<std::atomic<bool>> stopped_ =
                std::make_shared<std::atomic<bool>>(false);
    };
} // namespace

TEST_F(Small_ProgramStage, AProgramThatDoesNotStartIsReportedAtOnceAndSilent)
{
    ProgramStage stage = stage_of(RefusingProgram());

    EXPECT_TRUE(stopped_->load());
    EXPECT_EQ(played(stage), 0.0f);
}

TEST_F(Small_ProgramStage, AProgramThatBrokeOffIsNotStartedAgain)
{
    ProgramStage stage = stage_of(*stumbling_program());

    EXPECT_EQ(played(stage), 1.0f);
    EXPECT_EQ(played(stage), 0.0f);
    EXPECT_EQ(played(stage), 0.0f);
    EXPECT_TRUE(stopped_->load());
}

TEST_F(Small_ProgramStage, AKnobStandsAtItsStartBeforeThePanelTurnsIt)
{
    ProgramStage stage =
        stage_of(*TestSupport::knob_program({"grit", "Grit", "", 0.0f, 10.0f, 3.0f}));

    EXPECT_EQ(played(stage), 3.0f);
}
