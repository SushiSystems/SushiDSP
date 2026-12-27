/**************************************************************************/
/* test_blank_amplifier.cpp                                               */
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
 * @file test_blank_amplifier.cpp
 * @brief Tests the amplifier a person writes from nothing by its two halves.
 * @author Mustafa Garip
 */

#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/blank_gear/blank_amplifier.hpp>

#include "scaled_sine.hpp"
#include "support/in_memory_program.hpp"

namespace
{
    using SushiDSP::AmplifierSection;
    using SushiDSP::BlankAmplifier;

    /// @brief Plays an amplifier that takes the signal times four in front of the loop and halves
    /// it behind it.
    std::vector<float> played(AmplifierSection section)
    {
        BlankAmplifier amplifier;
        amplifier.modify({{},
                          {{"preamp", TestSupport::scaling_program(4.0f)},
                           {"power_amp", TestSupport::scaling_program(0.5f)}}});
        amplifier.set_section(section);
        return TestSupport::played_sine(amplifier);
    }
} // namespace

TEST(Small_BlankAmplifier, TheWholeRunsBothPrograms)
{
    EXPECT_EQ(played(AmplifierSection::Whole), TestSupport::scaled_sine(2.0f));
}

TEST(Small_BlankAmplifier, EachHalfRunsItsOwnProgram)
{
    EXPECT_EQ(played(AmplifierSection::Preamp), TestSupport::scaled_sine(4.0f));
    EXPECT_EQ(played(AmplifierSection::PowerAmp), TestSupport::scaled_sine(0.5f));
}
