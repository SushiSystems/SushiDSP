/**************************************************************************/
/* test_amplifier_inserts.cpp                                             */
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
 * @file test_amplifier_inserts.cpp
 * @brief Tests that the programs between an amplifier's parts rest together.
 * @author Mustafa Garip
 */

#include <array>
#include <cstddef>
#include <memory>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/circuits/amplifier/amplifier_inserts.hpp>

#include "counting_stage.hpp"

namespace
{
    using SushiDSP::ProgramSlot;

    /// @brief Returns what a slot makes of one silent sample.
    float played(ProgramSlot& slot)
    {
        constexpr std::array<float, 1> K_PANEL{0.0f};
        const float input = 0.0f;
        float output = 0.0f;
        return *slot.run(SushiDSP::PanelValues(K_PANEL.data()), &input, &output, 1);
    }

    /// @brief Returns a slot with a stage that counts its blocks.
    ProgramSlot counting()
    {
        return ProgramSlot(std::make_unique<TestSupport::CountingStage>());
    }
} // namespace

TEST(Small_AmplifierInserts, AResetReachesEveryProgram)
{
    SushiDSP::AmplifierInserts inserts{counting(), counting(), counting(), counting()};
    const std::array<ProgramSlot*, 4> slots{&inserts.input, &inserts.send, &inserts.power_stage,
                                            &inserts.output};
    std::array<float, 4> after{};
    for (ProgramSlot* slot : slots)
    {
        static_cast<void>(played(*slot));
    }

    inserts.reset();

    for (std::size_t slot = 0; slot < slots.size(); ++slot)
    {
        after[slot] = played(*slots[slot]);
    }
    EXPECT_EQ(after, (std::array<float, 4>{0.0f, 0.0f, 0.0f, 0.0f}));
}

TEST(Small_AmplifierInserts, TheStockAmplifierHasNone)
{
    const SushiDSP::AmplifierInserts inserts;

    EXPECT_FALSE(inserts.input.is_filled() || inserts.send.is_filled() ||
                 inserts.power_stage.is_filled() || inserts.output.is_filled());
}
