/**************************************************************************/
/* test_cabinet_alignment.cpp                                             */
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
 * @file test_cabinet_alignment.cpp
 * @brief Tests that the alignment finds the shift and the polarity that were put in.
 * @author Mustafa Garip
 */

#include <cmath>
#include <cstddef>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/math/fractional_delay.hpp>
#include <SushiDSP/nodes/cabinet/cabinet_alignment.hpp>

namespace
{
    constexpr double K_SAMPLE_RATE = 48000.0;
    constexpr double K_SAMPLES_PER_MS = 48.0;

    /// @brief Returns a source that holds a decaying tone, shifted and scaled.
    SushiDSP::CabinetSource shifted_tone(double shift, float scale)
    {
        std::vector<float> samples(400);
        for (std::size_t i = 0; i < samples.size(); ++i)
        {
            const float n = static_cast<float>(i);
            samples[i] = scale * std::sin(0.2f * n) * std::exp(-0.03f * n);
        }
        return SushiDSP::make_cabinet_source(SushiDSP::delayed(samples, shift, 600), K_SAMPLE_RATE,
                                             K_SAMPLE_RATE);
    }

    /// @brief Makes a cabinet of two responses at rest.
    SushiDSP::CabinetDesign pair()
    {
        SushiDSP::CabinetDesign design;
        design.responses.resize(2);
        return design;
    }
} // namespace

TEST(Small_CabinetAlignment, FindsTheShiftThatWasPutIn)
{
    const SushiDSP::CabinetSource early = shifted_tone(0.0, 1.0f);
    const SushiDSP::CabinetSource late = shifted_tone(12.0, 1.0f);

    const SushiDSP::CabinetDesign aligned =
        SushiDSP::align_to_first(pair(), {&late, &early}, K_SAMPLE_RATE);

    EXPECT_FLOAT_EQ(aligned.responses[0].delay_ms, 0.0f);
    EXPECT_NEAR(aligned.responses[1].delay_ms * K_SAMPLES_PER_MS, 12.0, 0.01);
}

TEST(Small_CabinetAlignment, FindsAFractionOfASample)
{
    const SushiDSP::CabinetSource early = shifted_tone(0.0, 1.0f);
    const SushiDSP::CabinetSource late = shifted_tone(12.4, 1.0f);

    const SushiDSP::CabinetDesign aligned =
        SushiDSP::align_to_first(pair(), {&late, &early}, K_SAMPLE_RATE);

    EXPECT_NEAR(aligned.responses[1].delay_ms * K_SAMPLES_PER_MS, 12.4, 0.05);
}

TEST(Small_CabinetAlignment, DelaysTheFirstWhenTheOtherIsLate)
{
    const SushiDSP::CabinetSource early = shifted_tone(0.0, 1.0f);
    const SushiDSP::CabinetSource late = shifted_tone(12.0, 1.0f);

    const SushiDSP::CabinetDesign aligned =
        SushiDSP::align_to_first(pair(), {&early, &late}, K_SAMPLE_RATE);

    EXPECT_NEAR(aligned.responses[0].delay_ms * K_SAMPLES_PER_MS, 12.0, 0.01);
    EXPECT_FLOAT_EQ(aligned.responses[1].delay_ms, 0.0f);
}

TEST(Small_CabinetAlignment, FindsAnInvertedResponse)
{
    const SushiDSP::CabinetSource upright = shifted_tone(0.0, 1.0f);
    const SushiDSP::CabinetSource inverted = shifted_tone(3.0, -0.5f);

    const SushiDSP::CabinetDesign aligned =
        SushiDSP::align_to_first(pair(), {&upright, &inverted}, K_SAMPLE_RATE);

    EXPECT_FALSE(aligned.responses[0].inverted);
    EXPECT_TRUE(aligned.responses[1].inverted);
}

TEST(Small_CabinetAlignment, LeavesAMissingResponseAlone)
{
    const SushiDSP::CabinetSource present = shifted_tone(0.0, 1.0f);
    SushiDSP::CabinetDesign design = pair();
    design.responses[0].delay_ms = 7.0f;

    const SushiDSP::CabinetDesign aligned =
        SushiDSP::align_to_first(design, {nullptr, &present}, K_SAMPLE_RATE);

    EXPECT_FLOAT_EQ(aligned.responses[0].delay_ms, 7.0f);
}
