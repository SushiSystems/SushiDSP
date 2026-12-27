/**************************************************************************/
/* test_file_name.cpp                                                     */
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
 * @file test_file_name.cpp
 * @brief Tests the parts of a path the host shows and joins.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include "file_name.hpp"

TEST(Small_FileName, TheNameIsTheLastPartOfThePath)
{
    EXPECT_EQ(file_name_of("C:\\takes\\solo.wav"), "solo.wav");
    EXPECT_EQ(file_name_of("takes/solo.wav"), "solo.wav");
    EXPECT_EQ(file_name_of("solo.wav"), "solo.wav");
}

TEST(Small_FileName, TheStemLosesOnlyTheLastExtension)
{
    EXPECT_EQ(file_stem_of("takes/solo.v2.wav"), "solo.v2");
    EXPECT_EQ(file_stem_of("takes.old/solo"), "solo");
}

TEST(Small_FileName, ANameThatBeginsWithItsOnlyDotHasNoExtension)
{
    EXPECT_EQ(file_stem_of("takes/.solo"), ".solo");
}

TEST(Small_FileName, AFolderAndANameAreJoinedByOneSeparator)
{
    EXPECT_EQ(path_in("takes", "solo.wav"), "takes/solo.wav");
    EXPECT_EQ(path_in("takes/", "solo.wav"), "takes/solo.wav");
    EXPECT_EQ(path_in("C:\\takes\\", "solo.wav"), "C:\\takes\\solo.wav");
    EXPECT_EQ(path_in("", "solo.wav"), "solo.wav");
}

TEST(Small_FileName, WhatASystemRefusesInANameBecomesADash)
{
    EXPECT_EQ(safe_file_name("AC/DC: live?"), "AC-DC- live-");
}

TEST(Small_FileName, ADotOrASpaceAtTheEndOfANameIsDropped)
{
    EXPECT_EQ(safe_file_name("Mine. "), "Mine");
}

TEST(Small_FileName, ANameOfNothingIsUnnamed)
{
    EXPECT_EQ(safe_file_name(""), "unnamed");
    EXPECT_EQ(safe_file_name("..."), "unnamed");
}

TEST(Small_FileName, ALongNameIsCutBetweenTwoLetters)
{
    // 79 bytes and then a letter of two, which the eightieth byte would halve.
    const std::string text = std::string(79, 'a') + "\xC3\xBC" + "b";

    EXPECT_EQ(safe_file_name(text), std::string(79, 'a'));
}

TEST(Small_FileName, AnExtensionIsReadWhateverItsCase)
{
    EXPECT_TRUE(has_extension("takes/Solo.WAV", ".wav"));
    EXPECT_FALSE(has_extension("takes/solo.wave", ".wav"));
    EXPECT_FALSE(has_extension(".wav", ".wav"));
}
