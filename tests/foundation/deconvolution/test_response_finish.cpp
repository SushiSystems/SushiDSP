/**************************************************************************/
/* test_response_finish.cpp                                               */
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
 * @file test_response_finish.cpp
 * @brief Tests the trim, the level and the length of finished responses.
 * @author Mustafa Garip
 */

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/deconvolution/response_finish.hpp>
#include <SushiDSP/foundation/io/ir_loader.hpp>

namespace
{
    /// @brief Holds the peak a ready response is levelled to.
    const float K_READY_PEAK = std::pow(10.0f, -0.3f / 20.0f);

    /// @brief Returns a response with one sound in it.
    SushiDSP::MeasuredResponse sound_at(std::size_t place, float level, std::size_t position = 0)
    {
        SushiDSP::MeasuredResponse response{std::vector<float>(24000, 0.0f), position};
        response.samples[place] = level;
        return response;
    }
} // namespace

TEST(Small_ResponseFinish, TheArrivalIsTheFirstLoudSampleBeforeThePeak)
{
    std::vector<float> response(4000, 0.0f);
    response[100] = 0.5f;
    response[2000] = 0.04f;
    response[2010] = -0.2f;
    response[2020] = 1.0f;

    EXPECT_EQ(SushiDSP::arrival_of(response, 48000.0), 2010u);
}

TEST(Small_ResponseFinish, AReadyResponseStartsHalfAMillisecondAheadOfItsSound)
{
    const std::vector<SushiDSP::Ir> finished =
        SushiDSP::finish_responses({sound_at(3000, 0.2f)}, 48000.0, {});

    ASSERT_EQ(finished.size(), 1u);
    EXPECT_EQ(finished[0].samples.size(), 9600u);
    EXPECT_NEAR(finished[0].samples[24], K_READY_PEAK, 1e-6f);
}

TEST(Small_ResponseFinish, TwoMicrophonesOfOneTakeKeepTheirDelayAndTheirLevels)
{
    const std::vector<SushiDSP::Ir> finished =
        SushiDSP::finish_responses({sound_at(3000, 0.4f), sound_at(3010, -0.1f, 5)}, 48000.0, {});

    ASSERT_EQ(finished.size(), 2u);
    EXPECT_NEAR(finished[0].samples[24], K_READY_PEAK, 1e-6f);
    EXPECT_NEAR(finished[1].samples[24 + 15], -0.25f * K_READY_PEAK, 1e-6f);
}

TEST(Small_ResponseFinish, AReadyResponseIsGivenTheRateAndTheLengthAskedFor)
{
    const std::vector<SushiDSP::Ir> finished = SushiDSP::finish_responses(
        {sound_at(3000, 0.2f)}, 96000.0, {SushiDSP::ResponseMode::Ready, 44100.0, 20.0});

    ASSERT_EQ(finished.size(), 1u);
    EXPECT_EQ(finished[0].sample_rate, 44100.0);
    EXPECT_EQ(finished[0].samples.size(), 882u);
}

TEST(Small_ResponseFinish, ARawResponseKeepsItsLevelItsRateAndItsEnd)
{
    const std::vector<SushiDSP::Ir> finished = SushiDSP::finish_responses(
        {sound_at(3000, 0.2f)}, 48000.0, {SushiDSP::ResponseMode::Raw, 44100.0, 20.0});

    ASSERT_EQ(finished.size(), 1u);
    EXPECT_EQ(finished[0].sample_rate, 48000.0);
    ASSERT_EQ(finished[0].samples.size(), 24000u - 600u);
    EXPECT_EQ(finished[0].samples[2400], 0.2f);
}

TEST(Small_ResponseFinish, TheLoaderCutsNothingFromAReadyResponse)
{
    const std::vector<SushiDSP::Ir> finished =
        SushiDSP::finish_responses({sound_at(3000, 0.2f)}, 48000.0, {});

    const SushiDSP::Ir loaded =
        SushiDSP::IrLoader::prepare(finished.at(0).samples, 48000.0, 48000.0);

    EXPECT_EQ(loaded.samples.size(), finished[0].samples.size());
}
