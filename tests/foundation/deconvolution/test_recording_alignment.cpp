/**************************************************************************/
/* test_recording_alignment.cpp                                           */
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
 * @file test_recording_alignment.cpp
 * @brief Tests what is found in a recording of a test tone.
 * @author Mustafa Garip
 */

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <random>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/deconvolution/recording_alignment.hpp>
#include <SushiDSP/foundation/math/sinc_resampler.hpp>

#include "known_cabinet.hpp"

namespace
{
    using SushiDSP::RecordingStatus;

    /// @brief Returns a tone short enough for a small test.
    SushiDSP::TestTone short_tone(double tail_seconds = 0.25)
    {
        SushiDSP::SweepDesign design;
        design.seconds = 1.0;
        design.tail_seconds = tail_seconds;
        return SushiDSP::make_test_tone(design);
    }

    /// @brief Returns a tone recorded a thousand samples late through the known cabinet.
    SushiDSP::Recording late_recording(const SushiDSP::TestTone& tone)
    {
        return {TestSupport::through_cabinet(tone.samples, 1000), tone.sample_rate};
    }

    /// @brief Adds a noise that is as loud at every sample, its sign drawn from a fixed seed.
    void add_noise(std::vector<float>& samples, float level)
    {
        std::mt19937 bits(7u);
        for (float& sample : samples)
        {
            sample += (bits() & 1u) != 0u ? level : -level;
        }
    }
} // namespace

TEST(Small_RecordingAlignment, ACleanRecordingIsUsableAndHasNoDrift)
{
    const SushiDSP::TestTone tone = short_tone();

    const SushiDSP::AlignedRecording aligned =
        SushiDSP::align_recording(late_recording(tone), tone);

    ASSERT_EQ(aligned.report.status, RecordingStatus::Usable);
    EXPECT_EQ(aligned.report.full_scale_samples, 0u);
    EXPECT_FALSE(aligned.report.is_tail_cut);
    ASSERT_TRUE(aligned.report.drift_ppm.has_value());
    EXPECT_NEAR(*aligned.report.drift_ppm, 0.0, 0.1);
}

TEST(Small_RecordingAlignment, ThePartThatAnswersTheSweepStarts50MsAheadOfIt)
{
    const SushiDSP::TestTone tone = short_tone();

    const SushiDSP::AlignedRecording aligned =
        SushiDSP::align_recording(late_recording(tone), tone);

    // The filters delay the marker by a few samples more than the thousand.
    EXPECT_NEAR(static_cast<double>(aligned.position),
                static_cast<double>(1000 + tone.sweep_begin - 2400), 12.0);
    EXPECT_EQ(aligned.samples.size(), 2400 + tone.sweep_length + tone.tail_length);
}

TEST(Medium_RecordingAlignment, ADriftThatWasPutInIsFound)
{
    const SushiDSP::TestTone tone = short_tone();
    SushiDSP::Recording recording = late_recording(tone);
    recording.samples =
        SushiDSP::SincResampler::resample(recording.samples, 48000.0, 48000.0 * (1.0 + 50e-6));

    const SushiDSP::AlignedRecording aligned = SushiDSP::align_recording(recording, tone);

    ASSERT_TRUE(aligned.report.drift_ppm.has_value());
    EXPECT_NEAR(*aligned.report.drift_ppm, 50.0, 0.1);
}

TEST(Small_RecordingAlignment, TheNoiseAheadOfTheToneIsMeasured)
{
    const SushiDSP::TestTone tone = short_tone();
    SushiDSP::Recording recording{tone.samples, tone.sample_rate};
    add_noise(recording.samples, 1e-3f);

    const SushiDSP::AlignedRecording aligned = SushiDSP::align_recording(recording, tone);

    // A sine of peak 0.501 over a noise of 0.001, less 0.3 dB for the fade-in.
    ASSERT_TRUE(aligned.report.signal_to_noise_db.has_value());
    EXPECT_NEAR(*aligned.report.signal_to_noise_db, 50.7, 0.5);
}

TEST(Small_RecordingAlignment, SamplesAtFullScaleAreCounted)
{
    const SushiDSP::TestTone tone = short_tone();
    SushiDSP::Recording recording = late_recording(tone);
    recording.samples[50000] = 1.0f;
    recording.samples[50001] = -1.0f;

    EXPECT_EQ(SushiDSP::align_recording(recording, tone).report.full_scale_samples, 2u);
}

TEST(Small_RecordingAlignment, ATailThatStillRingsAtTheLastMarkerIsReported)
{
    const SushiDSP::TestTone tone = short_tone(0.0);

    EXPECT_TRUE(SushiDSP::align_recording(late_recording(tone), tone).report.is_tail_cut);
}

TEST(Small_RecordingAlignment, ARecordingAtAnotherRateIsRefused)
{
    const SushiDSP::TestTone tone = short_tone();
    SushiDSP::Recording recording = late_recording(tone);
    recording.sample_rate = 44100.0;

    EXPECT_EQ(SushiDSP::align_recording(recording, tone).report.status,
              RecordingStatus::OtherSampleRate);
}

TEST(Small_RecordingAlignment, ARecordingWithoutTheLastMarkerIsRefused)
{
    const SushiDSP::TestTone tone = short_tone();
    SushiDSP::Recording recording{tone.samples, tone.sample_rate};
    recording.samples.resize(tone.last_marker - tone.first_marker);

    EXPECT_EQ(SushiDSP::align_recording(recording, tone).report.status, RecordingStatus::TooShort);
}

TEST(Small_RecordingAlignment, ASilentRecordingIsRefused)
{
    const SushiDSP::TestTone tone = short_tone();
    const SushiDSP::Recording recording{std::vector<float>(tone.samples.size(), 0.0f),
                                        tone.sample_rate};

    EXPECT_EQ(SushiDSP::align_recording(recording, tone).report.status, RecordingStatus::Silent);
}

TEST(Small_RecordingAlignment, ARecordingOfSomethingElseIsRefused)
{
    const SushiDSP::TestTone tone = short_tone();
    SushiDSP::Recording recording{std::vector<float>(tone.samples.size(), 0.0f), tone.sample_rate};
    add_noise(recording.samples, 0.1f);

    EXPECT_EQ(SushiDSP::align_recording(recording, tone).report.status,
              RecordingStatus::MarkerNotFound);
}
