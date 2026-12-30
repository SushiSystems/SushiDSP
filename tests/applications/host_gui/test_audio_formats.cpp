/**************************************************************************/
/* test_audio_formats.cpp                                                 */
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
 * @file test_audio_formats.cpp
 * @brief Checks which kinds of audio file a track takes and which of them are decoded first.
 * @author Mustafa Garip & Sushi Systems
 */

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "audio_formats.hpp"

using SushiDSP::host::audio_format_of;

TEST(Small_AudioFormats, AWavIsReadAsItIsAndAnMp3IsDecoded)
{
    ASSERT_NE(audio_format_of("C:/songs/take.WAV"), nullptr);
    EXPECT_EQ(audio_format_of("C:/songs/take.WAV")->decode, nullptr);
    ASSERT_NE(audio_format_of("C:/songs/song.Mp3"), nullptr);
    EXPECT_NE(audio_format_of("C:/songs/song.Mp3")->decode, nullptr);
}

TEST(Small_AudioFormats, AFileOfAnotherKindHasNone)
{
    EXPECT_EQ(audio_format_of("C:/songs/notes.txt"), nullptr);
    EXPECT_EQ(audio_format_of("C:/songs/wav"), nullptr);
}

TEST(Small_AudioFormats, TheExtensionsAreThoseAFileWindowOffers)
{
    EXPECT_EQ(SushiDSP::host::audio_extensions(), (std::vector<std::string>{".wav", ".mp3"}));
}
