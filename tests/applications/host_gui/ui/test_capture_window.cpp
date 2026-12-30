/**************************************************************************/
/* test_capture_window.cpp                                                */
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
 * @file test_capture_window.cpp
 * @brief Tests the window that makes a cabinet's responses from recordings of a test tone.
 * @author Mustafa Garip
 */

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/deconvolution/test_tone.hpp>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "audio_files.hpp"
#include "response_capture.hpp"
#include "ui/capture_window.hpp"

namespace
{
    /// @brief Holds the open window over files in memory and what it adds to a cabinet.
    class CaptureWindowCase : public ::testing::Test
    {
        protected:
            CaptureWindowCase()
            {
                window_.open("memory");
                screen_.show();
            }

            SushiDSP::host::InMemoryAudioFiles files_;
            std::vector<std::string> added_;
            ui::CaptureWindow window_{files_};
            TestSupport::InMemoryScreen screen_{[this](const ui::Canvas&)
                                                {
                                                    window_.draw(
                                                        [this](const std::string& path)
                                                        {
                                                            added_.push_back(path);
                                                            return std::string();
                                                        });
                                                }};
    };

    class Small_CaptureWindow : public CaptureWindowCase
    {
    };

    /// @brief Holds the window with a tone and one recording of it.
    class Medium_CaptureWindow : public CaptureWindowCase
    {
        protected:
            Medium_CaptureWindow()
            {
                SushiDSP::SweepDesign design;
                design.seconds = 1.0;
                design.tail_seconds = 0.25;
                EXPECT_EQ(ResponseCapture(files_).write_tone(design, "memory/tone.wav"), "");
                files_.add("memory/sm57.wav", 48000.0,
                           files_.recording("memory/tone.wav")->samples);
                window_.set_tone("memory/tone.wav");
                window_.add_recording("memory/sm57.wav");
                screen_.show();
            }

            /// @brief Waits for the responses and draws them.
            void finish()
            {
                window_.wait_until_idle();
                screen_.show();
            }
    };
} // namespace

TEST_F(Small_CaptureWindow, WithoutAToneNothingIsMade)
{
    window_.add_recording("memory/sm57.wav");
    screen_.show();

    screen_.click("Write WAV");

    EXPECT_FALSE(window_.is_working());
    EXPECT_TRUE(screen_.shows("No tone is chosen yet."));
}

TEST_F(Small_CaptureWindow, ARecordingAddedTwiceIsListedOnce)
{
    window_.add_recording("memory/sm57.wav");
    window_.add_recording("memory/sm57.wav");
    screen_.show();

    screen_.click("Remove");

    EXPECT_FALSE(screen_.shows("sm57.wav"));
}

TEST_F(Small_CaptureWindow, TheToneIsAsLongAsTheNumberTyped)
{
    screen_.double_click(screen_.place_of("15 s"));
    screen_.type("2");
    screen_.press(ImGuiKey_Enter);
    screen_.click("Save the tone...");

    screen_.click("Save");

    const SushiDSP::InMemoryRecording* const tone = files_.recording("memory/test tone.wav");
    ASSERT_NE(tone, nullptr);
    SushiDSP::SweepDesign two_seconds;
    two_seconds.seconds = 2.0;
    EXPECT_EQ(tone->frames(), SushiDSP::make_test_tone(two_seconds).samples.size());
}

TEST_F(Small_CaptureWindow, ADoubleClickOnTheUnitTypesTheWholeNumberAnew)
{
    ui::Vec2 unit = screen_.place_of("15 s");
    unit.x += 10.0f;

    screen_.double_click(unit);
    screen_.type("7.5");
    screen_.press(ImGuiKey_Enter);

    EXPECT_TRUE(screen_.shows("7.5 s"));
}

TEST_F(Small_CaptureWindow, ALengthPastTheRangeIsBroughtIntoIt)
{
    screen_.double_click(screen_.place_of("15 s"));

    screen_.type("900");
    screen_.press(ImGuiKey_Enter);

    EXPECT_TRUE(screen_.shows("120 s"));
}

TEST_F(Medium_CaptureWindow, WriteWavWritesTheResponsesAndAddsNone)
{
    screen_.click("Write WAV");
    finish();

    EXPECT_TRUE(files_.exists("memory/sm57 IR.wav"));
    EXPECT_TRUE(added_.empty());
}

TEST_F(Medium_CaptureWindow, AddToThisCabinetHandsTheWrittenFileOver)
{
    screen_.click("Add to this cabinet");
    finish();

    EXPECT_EQ(added_, std::vector<std::string>{"memory/sm57 IR.wav"});
}

TEST_F(Medium_CaptureWindow, ARawResponseIsNotAddedToACabinet)
{
    screen_.click("Raw");

    screen_.click("Add to this cabinet");
    finish();

    EXPECT_FALSE(window_.is_working());
    EXPECT_TRUE(added_.empty());
}
