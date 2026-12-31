/**************************************************************************/
/* test_guarded_audio_files.cpp                                           */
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
 * @file test_guarded_audio_files.cpp
 * @brief Tests that audio files on a computer nobody chose are left alone.
 * @author Mustafa Garip & Sushi Systems
 */

#include <stdexcept>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "guarded_audio_files.hpp"

namespace
{
    constexpr const char* K_HERE = "irs/one.wav";
    constexpr const char* K_THERE = "//studio/irs/one.wav";

    /// @brief Holds one file here and one on another computer, behind the guard.
    class Small_GuardedAudioFiles : public ::testing::Test
    {
        protected:
            Small_GuardedAudioFiles()
            {
                files_.add(K_HERE, 48000.0, {{0.5f, 0.25f}});
                files_.add(K_THERE, 48000.0, {{0.5f, 0.25f}});
            }

            SushiDSP::host::InMemoryAudioFiles files_;
            SushiDSP::host::GuardedAudioFiles guarded_{files_};
    };
} // namespace

TEST_F(Small_GuardedAudioFiles, AFileOfThisComputerIsRead)
{
    EXPECT_TRUE(guarded_.exists(K_HERE));
    EXPECT_EQ(guarded_.read(K_HERE).frames(), 2u);
    EXPECT_EQ(guarded_.list("irs"), std::vector<std::string>{K_HERE});
}

TEST_F(Small_GuardedAudioFiles, AFileOfAnotherComputerIsNeitherReadNorLookedFor)
{
    EXPECT_FALSE(guarded_.exists(K_THERE));
    EXPECT_THROW(guarded_.read(K_THERE), std::runtime_error);
    EXPECT_TRUE(guarded_.list("//studio/irs").empty());
}

TEST_F(Small_GuardedAudioFiles, NothingIsWrittenToAnotherComputer)
{
    const SushiDSP::AudioFileWriterOpener open =
        guarded_.writer_opener(SushiDSP::WavWriter::Format::Float32);

    EXPECT_THROW(open("//studio/irs/new.wav", 48000.0, 1u), std::runtime_error);

    EXPECT_FALSE(files_.exists("//studio/irs/new.wav"));
}

TEST_F(Small_GuardedAudioFiles, NothingIsDeletedOnAnotherComputer)
{
    EXPECT_NE(guarded_.remove(K_THERE), "");

    EXPECT_TRUE(files_.exists(K_THERE));
}

TEST_F(Small_GuardedAudioFiles, AChosenPathAllowsTheFilesOfItsComputer)
{
    guarded_.allow("\\\\STUDIO\\takes\\solo.wav");

    EXPECT_TRUE(guarded_.exists(K_THERE));
    EXPECT_EQ(guarded_.read(K_THERE).frames(), 2u);
}

TEST_F(Small_GuardedAudioFiles, APathThatNamesNoComputerIsNeverAllowed)
{
    guarded_.allow("//./pipe/one");
    guarded_.allow("//studio/irs/one.wav");

    EXPECT_FALSE(guarded_.allows("//./pipe/one"));
    EXPECT_FALSE(guarded_.allows("//./unc/studio/../evil/irs/one.wav"));
}

TEST_F(Small_GuardedAudioFiles, AChosenPathAllowsNoOtherComputer)
{
    guarded_.allow("//elsewhere/takes/solo.wav");
    guarded_.allow(K_HERE);

    EXPECT_FALSE(guarded_.allows(K_THERE));
}
