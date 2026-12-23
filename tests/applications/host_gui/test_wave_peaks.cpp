/**************************************************************************/
/* test_wave_peaks.cpp                                                    */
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
 * @file test_wave_peaks.cpp
 * @brief Tests the picture WavePeaks keeps of a sound.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cstddef>
#include <vector>

#include <gtest/gtest.h>

#include "wave_peaks.hpp"

namespace
{
    /// @brief Holds how many frames the tests' sound lasts: enough for four levels.
    constexpr std::size_t K_FRAMES = 100000;

    /// @brief Builds a quiet sound with one peak up and one down.
    std::vector<float> two_peaks()
    {
        std::vector<float> samples(K_FRAMES, 0.1f);
        samples[20000] = 0.9f;
        samples[70000] = -0.8f;
        return samples;
    }

    /// @brief Draws a sound in one piece.
    WavePeaks picture_of(const std::vector<float>& samples)
    {
        WavePeaks peaks;
        peaks.append(samples.data(), nullptr, samples.size());
        return peaks;
    }
} // namespace

TEST(Small_WavePeaks, TheWholeSoundShowsItsLowestAndHighestSample)
{
    const WaveExtent extent = picture_of(two_peaks()).over(0, K_FRAMES);

    EXPECT_EQ(extent.low, -0.8f);
    EXPECT_EQ(extent.high, 0.9f);
}

TEST(Small_WavePeaks, AStretchShowsOnlyWhatIsNearIt)
{
    const WaveExtent extent = picture_of(two_peaks()).over(40000, 40100);

    EXPECT_EQ(extent.low, 0.1f);
    EXPECT_EQ(extent.high, 0.1f);
}

TEST(Small_WavePeaks, ASinglePeakIsNeverLostWhateverTheZoom)
{
    const WavePeaks peaks = picture_of(two_peaks());

    EXPECT_EQ(peaks.over(20000, 20001).high, 0.9f);
    EXPECT_EQ(peaks.over(19000, 21000).high, 0.9f);
    EXPECT_EQ(peaks.over(0, 50000).high, 0.9f);
}

TEST(Small_WavePeaks, ASoundThatGrowsShowsTheSameAsOneAddedAtOnce)
{
    const std::vector<float> samples = two_peaks();
    WavePeaks grown;
    for (std::size_t frame = 0; frame < K_FRAMES; frame += 1000)
    {
        grown.append(samples.data() + frame, nullptr, 1000);
    }

    EXPECT_EQ(grown.frames(), K_FRAMES);
    EXPECT_EQ(grown.over(0, K_FRAMES).high, 0.9f);
    EXPECT_EQ(grown.over(69900, 70100).low, -0.8f);
    EXPECT_EQ(grown.over(40000, 40100).high, 0.1f);
}

TEST(Small_WavePeaks, ASecondChannelWidensThePicture)
{
    const std::vector<float> left(64, 0.2f);
    const std::vector<float> right(64, -0.6f);
    WavePeaks peaks;

    peaks.append(left.data(), right.data(), left.size());

    EXPECT_EQ(peaks.over(0, 64).low, -0.6f);
    EXPECT_EQ(peaks.over(0, 64).high, 0.2f);
}

TEST(Small_WavePeaks, PastTheEndThereIsNothing)
{
    const WaveExtent extent = picture_of(two_peaks()).over(K_FRAMES, K_FRAMES + 100);

    EXPECT_EQ(extent.low, 0.0f);
    EXPECT_EQ(extent.high, 0.0f);
}
