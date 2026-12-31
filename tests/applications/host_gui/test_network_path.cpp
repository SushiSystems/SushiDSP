/**************************************************************************/
/* test_network_path.cpp                                                  */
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
 * @file test_network_path.cpp
 * @brief Tests which computer is read out of a path.
 * @author Mustafa Garip & Sushi Systems
 */

#include <gtest/gtest.h>

#include "network_path.hpp"

TEST(Small_NetworkPath, APathOfThisComputerNamesNone)
{
    EXPECT_EQ(computer_of("C:\\irs\\one.wav"), "");
    EXPECT_EQ(computer_of("/home/irs/one.wav"), "");
    EXPECT_EQ(computer_of("irs//one.wav"), "");
    EXPECT_EQ(computer_of(""), "");
}

TEST(Small_NetworkPath, ASharesComputerIsReadWhateverItsSeparatorsAndCase)
{
    EXPECT_EQ(computer_of("\\\\Studio\\irs\\one.wav"), "studio");
    EXPECT_EQ(computer_of("//studio/irs/one.wav"), "studio");
    EXPECT_EQ(computer_of("\\/STUDIO\\irs"), "studio");
    EXPECT_EQ(computer_of("\\\\studio"), "studio");
}

TEST(Small_NetworkPath, ADevicePathToAShareNamesTheSharesComputer)
{
    EXPECT_EQ(computer_of("\\\\?\\UNC\\studio\\irs\\one.wav"), "studio");
    EXPECT_EQ(computer_of("\\\\.\\unc\\studio\\irs\\one.wav"), "studio");
    EXPECT_EQ(computer_of("\\??\\UNC\\studio\\irs\\one.wav"), "studio");
}

TEST(Small_NetworkPath, AnyOtherDevicePathNamesNoComputerPlainly)
{
    EXPECT_EQ(computer_of("\\\\.\\pipe\\one"), K_NO_COMPUTER);
    EXPECT_EQ(computer_of("\\\\?\\GLOBALROOT\\one"), K_NO_COMPUTER);
    EXPECT_EQ(computer_of("\\\\\\studio\\one"), K_NO_COMPUTER);
}

TEST(Small_NetworkPath, APathThatClimbsNamesNoComputerPlainly)
{
    EXPECT_EQ(computer_of("\\\\.\\UNC\\studio\\..\\evil\\irs"), K_NO_COMPUTER);
    EXPECT_EQ(computer_of("\\\\studio\\..\\evil\\irs"), K_NO_COMPUTER);
    EXPECT_EQ(computer_of("\\\\.\\UNC\\.\\evil\\irs"), K_NO_COMPUTER);
}
