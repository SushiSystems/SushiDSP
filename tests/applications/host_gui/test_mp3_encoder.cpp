/**************************************************************************/
/* test_mp3_encoder.cpp                                                   */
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
 * @file test_mp3_encoder.cpp
 * @brief Checks that an encoded file decodes to the tone that went in.
 * @author Mustafa Garip & Sushi Systems
 */

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "applications/host_gui/remove_at_exit.hpp"
#include "mp3_decoder.hpp"
#include "mp3_encoder.hpp"

namespace
{
    constexpr double K_RATE = 48000.0;
    constexpr double K_TONE_HZ = 1000.0;
    constexpr std::uint32_t K_FRAMES = 48000;
    constexpr double K_PI = 3.14159265358979323846;

    /// @brief Returns the root mean square of the middle half of a signal.
    double middle_rms(const std::vector<float>& samples)
    {
        const std::size_t begin = samples.size() / 4;
        const std::size_t end = begin + samples.size() / 2;
        double sum = 0.0;
        for (std::size_t frame = begin; frame < end; ++frame)
        {
            sum += static_cast<double>(samples[frame]) * static_cast<double>(samples[frame]);
        }
        return std::sqrt(sum / static_cast<double>(end - begin));
    }

    /// @brief Returns a second of a sine at half of full scale.
    std::vector<float> tone()
    {
        std::vector<float> samples(K_FRAMES);
        for (std::uint32_t frame = 0; frame < K_FRAMES; ++frame)
        {
            samples[frame] = static_cast<float>(
                0.5 * std::sin(2.0 * K_PI * K_TONE_HZ * static_cast<double>(frame) / K_RATE));
        }
        return samples;
    }
} // namespace

// The bound on the level is derived in tests/applications/host_gui/README.md.
TEST(Medium_Mp3Encoder, AnEncodedToneDecodesAtItsRateItsLengthAndItsLevel)
{
    const std::string path = ::testing::TempDir() + "sushidsp_mp3_encoder_tone.mp3";
    const TestSupport::RemoveAtExit guard(path);
    const std::vector<float> samples = tone();
    SushiDSP::host::Mp3Encoder encoder(path, K_RATE, 320);
    encoder.append(samples.data(), samples.data(), K_FRAMES);
    encoder.close();

    const SushiDSP::host::DecodedAudio decoded = SushiDSP::host::decode_mp3(path);

    EXPECT_EQ(decoded.sample_rate, K_RATE);
    ASSERT_EQ(decoded.channels.size(), 2u);
    EXPECT_GE(decoded.channels[0].size(), K_FRAMES);
    EXPECT_NEAR(20.0 * std::log10(middle_rms(decoded.channels[0]) / (0.5 / std::sqrt(2.0))), 0.0,
                0.5);
}

TEST(Medium_Mp3Encoder, AFileThatCannotBeCreatedIsRefused)
{
    const std::string path = ::testing::TempDir() + "sushidsp_no_such_folder/tone.mp3";

    EXPECT_THROW(SushiDSP::host::Mp3Encoder(path, K_RATE, 320), std::runtime_error);
}
