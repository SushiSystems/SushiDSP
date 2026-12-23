/**************************************************************************/
/* test_take_reader.cpp                                                   */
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
 * @file test_take_reader.cpp
 * @brief Tests what the take readers make of a file.
 * @author Mustafa Garip & Sushi Systems
 */

#include <chrono>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include <gtest/gtest.h>

#include "audio_files.hpp"
#include "take_reader.hpp"

namespace
{
    constexpr double K_RATE = 48000.0;

    /// @brief Holds files at the session's rate, at half of it and one that does not parse.
    class Small_TakeReader : public ::testing::Test
    {
        protected:
            Small_TakeReader()
            {
                files_.add("same.wav", K_RATE, {std::vector<float>(1000, 0.5f)});
                files_.add("half.wav", K_RATE / 2.0, {std::vector<float>(1000, 0.5f)});
                files_.add_unreadable("broken.wav");
            }

            SushiDSP::host::InMemoryAudioFiles files_;
    };

    /// @brief Holds the cases that wait for the reader's thread.
    class Medium_TakeReader : public Small_TakeReader
    {
        protected:
            /// @brief Waits until a reader gave back so many files, or for four seconds.
            /// @return The files' names.
            static std::vector<std::string> wait_for(TakeReader& reader, std::size_t count)
            {
                std::vector<std::string> names;
                const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(4);
                while (names.size() < count && std::chrono::steady_clock::now() < deadline)
                {
                    for (const ReadTake& read : reader.collect())
                    {
                        names.push_back(read.path);
                    }
                    std::this_thread::yield();
                }
                return names;
            }
    };
} // namespace

TEST_F(Small_TakeReader, AFileAtTheSessionsRateIsReadAsItIs)
{
    const ReadTake read = read_take(files_, "same.wav", K_RATE);

    ASSERT_NE(read.take, nullptr);
    EXPECT_EQ(read.take->frames(), 1000u);
    EXPECT_EQ(read.take->channel(0)[500], 0.5f);
    EXPECT_EQ(read.peaks->over(0, 1000).high, 0.5f);
    EXPECT_EQ(read.problem, "");
}

TEST_F(Small_TakeReader, AFileAtAnotherRateKeepsItsLengthInSeconds)
{
    const ReadTake read = read_take(files_, "half.wav", K_RATE);

    ASSERT_NE(read.take, nullptr);
    EXPECT_EQ(read.take->sample_rate(), K_RATE);
    EXPECT_EQ(read.take->frames(), 2000u);
    EXPECT_EQ(read.peaks->frames(), 2000u);
}

TEST_F(Small_TakeReader, AFileThatDoesNotParseGivesAReasonAndNoSound)
{
    const ReadTake read = read_take(files_, "broken.wav", K_RATE);

    EXPECT_EQ(read.take, nullptr);
    EXPECT_NE(read.problem, "");
}

TEST_F(Small_TakeReader, TheImmediateReaderHasTheFileOnTheNextLine)
{
    const std::unique_ptr<TakeReader> reader = make_immediate_take_reader(files_, K_RATE);

    reader->request("same.wav");

    EXPECT_EQ(reader->collect().size(), 1u);
    EXPECT_TRUE(reader->collect().empty());
}

TEST_F(Medium_TakeReader, TheBackgroundReaderGivesTheFilesBackInTheirOrder)
{
    const std::unique_ptr<TakeReader> reader = make_background_take_reader(files_, K_RATE);

    reader->request("half.wav");
    reader->request("broken.wav");
    reader->request("same.wav");

    EXPECT_EQ(wait_for(*reader, 3),
              (std::vector<std::string>{"half.wav", "broken.wav", "same.wav"}));
}

TEST_F(Medium_TakeReader, TheBackgroundReaderGoesAwayWithFilesStillWaiting)
{
    std::unique_ptr<TakeReader> reader = make_background_take_reader(files_, K_RATE);
    for (int file = 0; file < 50; ++file)
    {
        reader->request("half.wav");
    }

    reader.reset();

    EXPECT_EQ(reader, nullptr);
}
