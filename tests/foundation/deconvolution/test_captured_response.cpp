/**************************************************************************/
/* test_captured_response.cpp                                             */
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
 * @file test_captured_response.cpp
 * @brief Tests the whole way from recordings of a tone to responses against a known cabinet.
 * @author Mustafa Garip
 */

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/deconvolution/captured_response.hpp>
#include <SushiDSP/foundation/math/exponential_sweep.hpp>
#include <SushiDSP/foundation/math/sinc_resampler.hpp>

#include "known_cabinet.hpp"

namespace
{
    constexpr std::size_t K_LENGTH = 9600;
    const SushiDSP::ResponseFormat K_RAW{SushiDSP::ResponseMode::Raw, 48000.0, 200.0};

    /// @brief Returns a tone with a sweep of that many seconds.
    SushiDSP::TestTone tone_of(double seconds)
    {
        SushiDSP::SweepDesign design;
        design.seconds = seconds;
        design.tail_seconds = 0.25;
        return SushiDSP::make_test_tone(design);
    }

    /// @brief Returns a raw response from the moment the cabinet was struck.
    std::vector<float> struck_part(const SushiDSP::CapturedResponse& result,
                                   const std::vector<float>& truth)
    {
        // Raw starts 2400 samples ahead of the arrival, which lies a little into the true response.
        const std::size_t begin = 2400 - SushiDSP::arrival_of(truth, 48000.0);
        const std::vector<float>& samples = result.response.value().samples;
        const auto first = samples.begin() + static_cast<std::ptrdiff_t>(begin);
        return {first,
                first + static_cast<std::ptrdiff_t>(std::min(K_LENGTH, samples.size() - begin))};
    }

    float peak_of(const std::vector<float>& samples)
    {
        const auto [low, high] = std::minmax_element(samples.begin(), samples.end());
        return std::max(-*low, *high);
    }
} // namespace

TEST(Small_CapturedResponse, ACabinetComesBackFromItsRecording)
{
    const SushiDSP::TestTone tone = tone_of(1.0);
    const std::vector<float> truth = TestSupport::cabinet_response(K_LENGTH);

    const std::vector<SushiDSP::CapturedResponse> results = SushiDSP::capture_responses(
        tone, {{TestSupport::through_cabinet(tone.samples, 777), 48000.0}}, K_RAW);

    ASSERT_TRUE(results.at(0).response.has_value());
    EXPECT_LT(TestSupport::response_error(struck_part(results[0], truth), truth).null_db, -80.0);
}

TEST(Medium_CapturedResponse, TheDistortionOfASpeakerStaysOutOfTheResponse)
{
    const SushiDSP::TestTone tone = tone_of(3.0);
    const std::vector<float> truth = TestSupport::cabinet_response(K_LENGTH);
    std::vector<float> driven = tone.samples;
    for (float& sample : driven)
    {
        sample += 0.03f * sample * sample + 0.02f * sample * sample * sample;
    }

    const std::vector<SushiDSP::CapturedResponse> results = SushiDSP::capture_responses(
        tone, {{TestSupport::through_cabinet(driven, 777), 48000.0}}, K_RAW);

    // The cubic part adds to the linear gain, so the gain is matched first.
    ASSERT_TRUE(results.at(0).response.has_value());
    const std::vector<float> measured = struck_part(results[0], truth);
    const double gain = TestSupport::closest_gain(measured, truth);
    EXPECT_LT(TestSupport::response_error(measured, truth, gain).null_db, -70.0);
}

TEST(Medium_CapturedResponse, ADriftBetweenTheClocksLeavesTheMagnitudeAlone)
{
    const SushiDSP::TestTone tone = tone_of(1.0);
    const std::vector<float> truth = TestSupport::cabinet_response(K_LENGTH);
    const std::vector<float> recorded = SushiDSP::SincResampler::resample(
        TestSupport::through_cabinet(tone.samples, 777), 48000.0, 48000.0 * (1.0 + 100e-6));

    const std::vector<SushiDSP::CapturedResponse> results =
        SushiDSP::capture_responses(tone, {{recorded, 48000.0}}, K_RAW);

    ASSERT_TRUE(results.at(0).response.has_value());
    const std::vector<float>& whole = results[0].response->samples;
    EXPECT_LT(TestSupport::response_error(whole, truth).magnitude_db, 0.05);
}

TEST(Small_CapturedResponse, AnotherProgramsToneGivesTheSameCabinet)
{
    std::vector<float> samples = SushiDSP::exponential_sweep(48000.0, 20.0, 20000.0, 1.0, 0.5f);
    samples.resize(samples.size() + 12000, 0.0f);
    const std::vector<float> truth = TestSupport::cabinet_response(K_LENGTH);

    const std::vector<SushiDSP::CapturedResponse> results = SushiDSP::capture_responses(
        SushiDSP::read_test_tone(samples, 48000.0),
        {{TestSupport::through_cabinet(samples, 2500), 48000.0}}, K_RAW);

    ASSERT_TRUE(results.at(0).response.has_value());
    EXPECT_FALSE(results[0].report.drift_ppm.has_value());
    EXPECT_LT(TestSupport::response_error(struck_part(results[0], truth), truth).null_db, -70.0);
}

TEST(Small_CapturedResponse, TwoMicrophonesOfOneTakeShareTheirGain)
{
    const SushiDSP::TestTone tone = tone_of(1.0);
    std::vector<float> far = TestSupport::through_cabinet(tone.samples, 787);
    for (float& sample : far)
    {
        sample *= 0.5f;
    }

    const std::vector<SushiDSP::CapturedResponse> results = SushiDSP::capture_responses(
        tone, {{TestSupport::through_cabinet(tone.samples, 777), 48000.0}, {far, 48000.0}});

    ASSERT_TRUE(results.at(0).response.has_value() && results.at(1).response.has_value());
    const std::vector<float>& near_mic = results[0].response->samples;
    const std::vector<float>& far_mic = results[1].response->samples;
    const auto loudest = [](const std::vector<float>& response)
    {
        return std::max_element(response.begin(), response.end()) - response.begin();
    };
    EXPECT_EQ(loudest(far_mic) - loudest(near_mic), 10);
    EXPECT_NEAR(peak_of(far_mic) / peak_of(near_mic), 0.5f, 1e-4f);
}

TEST(Small_CapturedResponse, RecordingsOfTwoTakesAreEachLevelled)
{
    const SushiDSP::TestTone tone = tone_of(1.0);
    std::vector<float> later = TestSupport::through_cabinet(tone.samples, 9000);
    for (float& sample : later)
    {
        sample *= 0.5f;
    }

    const std::vector<SushiDSP::CapturedResponse> results = SushiDSP::capture_responses(
        tone, {{TestSupport::through_cabinet(tone.samples, 777), 48000.0}, {later, 48000.0}});

    ASSERT_TRUE(results.at(0).response.has_value() && results.at(1).response.has_value());
    EXPECT_NEAR(peak_of(results[0].response->samples), std::pow(10.0f, -0.3f / 20.0f), 1e-5f);
    EXPECT_NEAR(peak_of(results[1].response->samples), std::pow(10.0f, -0.3f / 20.0f), 1e-5f);
}

TEST(Small_CapturedResponse, ARefusedRecordingLeavesTheOthersTheirPlaces)
{
    const SushiDSP::TestTone tone = tone_of(1.0);

    const std::vector<SushiDSP::CapturedResponse> results =
        SushiDSP::capture_responses(tone, {{std::vector<float>(1000, 0.1f), 48000.0},
                                           {TestSupport::through_cabinet(tone.samples), 48000.0}});

    ASSERT_EQ(results.size(), 2u);
    EXPECT_EQ(results[0].report.status, SushiDSP::RecordingStatus::TooShort);
    EXPECT_FALSE(results[0].response.has_value());
    EXPECT_TRUE(results[1].response.has_value());
}
