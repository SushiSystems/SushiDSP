/**************************************************************************/
/* test_response_capture.cpp                                              */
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
 * @file test_response_capture.cpp
 * @brief Tests the way from recorded files of a test tone to files of impulse responses.
 * @author Mustafa Garip
 */

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "audio_files.hpp"
#include "response_capture.hpp"

namespace
{
    /// @brief Holds a tone of one second and the files round it.
    class Small_ResponseCapture : public ::testing::Test
    {
        protected:
            Small_ResponseCapture()
            {
                SushiDSP::SweepDesign design;
                design.seconds = 1.0;
                design.tail_seconds = 0.25;
                EXPECT_EQ(capture_.write_tone(design, "memory/tone.wav"), "");
                tone_ = files_.recording("memory/tone.wav")->samples[0];
            }

            SushiDSP::host::InMemoryAudioFiles files_;
            ResponseCapture capture_{files_};
            std::vector<float> tone_;
    };
} // namespace

TEST_F(Small_ResponseCapture, AReadyResponseIsWrittenBesideItsRecording)
{
    files_.add("memory/sm57.wav", 48000.0, {tone_});

    const CaptureResult result = capture_.run("memory/tone.wav", {"memory/sm57.wav"}, {});

    ASSERT_EQ(result.rows.size(), 1u);
    EXPECT_EQ(result.rows[0].name, "sm57.wav");
    EXPECT_EQ(result.rows[0].written, "memory/sm57 IR.wav");
    ASSERT_NE(files_.recording("memory/sm57 IR.wav"), nullptr);
    EXPECT_EQ(files_.recording("memory/sm57 IR.wav")->frames(), 9600u);
}

TEST_F(Small_ResponseCapture, EachChannelOfARecordingGetsItsOwnFile)
{
    files_.add("memory/pair.wav", 48000.0, {tone_, tone_});

    const CaptureResult result = capture_.run("memory/tone.wav", {"memory/pair.wav"}, {});

    ASSERT_EQ(result.rows.size(), 2u);
    EXPECT_EQ(result.rows[0].written, "memory/pair ch 1 IR.wav");
    EXPECT_EQ(result.rows[1].written, "memory/pair ch 2 IR.wav");
}

TEST_F(Small_ResponseCapture, AnEarlierResponseIsNotReplaced)
{
    files_.add("memory/sm57.wav", 48000.0, {tone_});
    files_.add("memory/sm57 IR.wav", 48000.0, {{1.0f}});

    const CaptureResult result = capture_.run("memory/tone.wav", {"memory/sm57.wav"}, {});

    EXPECT_EQ(result.rows.at(0).written, "memory/sm57 IR 2.wav");
    EXPECT_EQ(files_.recording("memory/sm57 IR.wav")->frames(), 1u);
}

TEST_F(Small_ResponseCapture, AFileThatCannotBeReadLeavesTheOthersAlone)
{
    files_.add_unreadable("memory/broken.wav");
    files_.add("memory/sm57.wav", 48000.0, {tone_});

    const CaptureResult result =
        capture_.run("memory/tone.wav", {"memory/broken.wav", "memory/sm57.wav"}, {});

    ASSERT_EQ(result.rows.size(), 2u);
    EXPECT_EQ(result.rows[0].written, "");
    EXPECT_NE(result.rows[0].line, "");
    EXPECT_EQ(result.rows[1].written, "memory/sm57 IR.wav");
}

TEST_F(Small_ResponseCapture, AResponseThatCannotBeWrittenSaysWhy)
{
    files_.add("memory/sm57.wav", 48000.0, {tone_});
    files_.refuse_writing("memory/sm57 IR.wav");

    const CaptureResult result = capture_.run("memory/tone.wav", {"memory/sm57.wav"}, {});

    EXPECT_EQ(result.rows.at(0).written, "");
    EXPECT_NE(result.rows[0].line, "");
}

TEST_F(Small_ResponseCapture, AMissingToneStopsTheRun)
{
    files_.add("memory/sm57.wav", 48000.0, {tone_});

    const CaptureResult result = capture_.run("memory/none.wav", {"memory/sm57.wav"}, {});

    EXPECT_NE(result.refusal, "");
    EXPECT_TRUE(result.rows.empty());
}

TEST(Small_ResponseCaptureText, AFaultlessRecordingIsNotDoubtful)
{
    SushiDSP::RecordingReport report;
    report.drift_ppm = 21.04;
    report.signal_to_noise_db = 71.0;

    EXPECT_EQ(describe(report), "Drift 21.0 ppm, 71.0 dB over the noise");
    EXPECT_FALSE(is_doubtful(report));
}

TEST(Small_ResponseCaptureText, EveryFaultIsNamed)
{
    SushiDSP::RecordingReport report;
    report.signal_to_noise_db = 30.0;
    report.full_scale_samples = 3;
    report.is_tail_cut = true;

    EXPECT_EQ(describe(report), "Drift unknown, 30.0 dB over the noise (noisy), clipped: lower the "
                                "input, still ringing at the end: use a longer tail");
    EXPECT_TRUE(is_doubtful(report));
}
