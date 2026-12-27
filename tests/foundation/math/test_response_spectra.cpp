/**************************************************************************/
/* test_response_spectra.cpp                                              */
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
 * @file test_response_spectra.cpp
 * @brief Tests an impulse response cut into transformed partitions.
 * @author Mustafa Garip
 */

#include <cmath>
#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/math/response_spectra.hpp>

namespace
{
    using SushiDSP::ResponseSpectra;

    constexpr std::uint32_t K_PARTITION = 64;

    /// @brief Returns how far a partition's spectrum is from one value at every frequency.
    float distance_from(const ResponseSpectra& response, std::uint32_t partition, float value)
    {
        float worst = 0.0f;
        for (std::uint32_t bin = 0; bin < 2 * K_PARTITION; ++bin)
        {
            worst = std::fmax(worst, std::fabs(response.real(partition)[bin] - value));
            worst = std::fmax(worst, std::fabs(response.imaginary(partition)[bin]));
        }
        return worst;
    }
} // namespace

TEST(Small_ResponseSpectra, APartlyFilledPartitionCountsAsOne)
{
    EXPECT_EQ(ResponseSpectra::partitions_for(K_PARTITION, 0), 1u);
    EXPECT_EQ(ResponseSpectra::partitions_for(K_PARTITION, K_PARTITION), 1u);
    EXPECT_EQ(ResponseSpectra::partitions_for(K_PARTITION, K_PARTITION + 1), 2u);
}

TEST(Small_ResponseSpectra, ASampleIsTransformedInThePartitionItStandsIn)
{
    std::vector<float> samples(K_PARTITION + 1, 0.0f);
    samples[K_PARTITION] = 0.5f;
    const ResponseSpectra response(K_PARTITION, samples.data(), K_PARTITION + 1);

    EXPECT_EQ(response.partition_count(), 2u);
    EXPECT_LT(distance_from(response, 0, 0.0f), 1.0e-6f);
    EXPECT_LT(distance_from(response, 1, 0.5f), 1.0e-6f);
}

TEST(Small_ResponseSpectra, AnEmptyResponseIsOneSilentPartition)
{
    const ResponseSpectra response(K_PARTITION, nullptr, 0);

    EXPECT_EQ(response.partition_count(), 1u);
    EXPECT_EQ(distance_from(response, 0, 0.0f), 0.0f);
}
