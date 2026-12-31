/**************************************************************************/
/* test_speaker_name.cpp                                                  */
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
 * @file test_speaker_name.cpp
 * @brief Checks what a speaker is called on screen.
 * @author Mustafa Garip
 */

#include <gtest/gtest.h>

#include "ui/speaker_name.hpp"

TEST(Small_SpeakerName, AComputedSpeakerCarriesItsModelsName)
{
    EXPECT_EQ(ui::name_of({"moss50", "", ""}), "Moss 50");
}

TEST(Small_SpeakerName, ARecordedSpeakerCarriesItsFilesName)
{
    EXPECT_EQ(ui::name_of({"moss50", "irs/cone edge.wav", ""}), "cone edge");
}

TEST(Small_SpeakerName, AModelNoOneKnowsKeepsItsId)
{
    EXPECT_EQ(ui::name_of({"none", "", ""}), "none");
}
