/**************************************************************************/
/* test_cabinet_source.cpp                                                */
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
 * @file test_cabinet_source.cpp
 * @brief Tests what is read of a response's file before a cabinet uses it.
 * @author Mustafa Garip
 */

#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/nodes/cabinet/cabinet_source.hpp>

namespace
{
    constexpr double K_RATE = 48000.0;

    /// @brief Returns a decaying tone of a hundredth of a second at 48 kHz.
    std::vector<float> tone(float level)
    {
        std::vector<float> samples(480);
        for (std::size_t i = 0; i < samples.size(); ++i)
        {
            const float n = static_cast<float>(i);
            samples[i] = level * std::cos(0.1f * n) * std::exp(-0.02f * n);
        }
        return samples;
    }
} // namespace

TEST(Small_CabinetSource, ASoundIsNamedByItsSha256)
{
    // The digest of nothing, as FIPS 180-4's examples print it.
    EXPECT_EQ(SushiDSP::response_hash({}),
              "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
}

TEST(Small_CabinetSource, TheNameIsThatOfTheFileAtAnyRate)
{
    EXPECT_EQ(SushiDSP::make_cabinet_source(tone(0.5f), K_RATE, K_RATE).hash,
              SushiDSP::make_cabinet_source(tone(0.5f), K_RATE, 2.0 * K_RATE).hash);
}

TEST(Small_CabinetSource, ASoundIsBroughtToTheRateItIsPlayedAt)
{
    const SushiDSP::CabinetSource source =
        SushiDSP::make_cabinet_source(tone(0.5f), K_RATE, 2.0 * K_RATE);

    EXPECT_EQ(source.sample_rate, 2.0 * K_RATE);
    EXPECT_NEAR(static_cast<double>(source.samples.size()), 960.0, 2.0);
}

TEST(Small_CabinetSource, ALouderFileIsTurnedDownByAsMuch)
{
    const double quiet = SushiDSP::make_cabinet_source(tone(0.25f), K_RATE, K_RATE).gain;
    const double loud = SushiDSP::make_cabinet_source(tone(0.5f), K_RATE, K_RATE).gain;

    EXPECT_NEAR(quiet / loud, 2.0, 1.0e-6);
}

TEST(Small_CabinetSource, ARateOfNothingIsRefused)
{
    EXPECT_THROW(static_cast<void>(SushiDSP::make_cabinet_source(tone(0.5f), 0.0, K_RATE)),
                 std::invalid_argument);
}
