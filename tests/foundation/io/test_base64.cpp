/**************************************************************************/
/* test_base64.cpp                                                        */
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
 * @file test_base64.cpp
 * @brief Tests how bytes are written into a text file.
 * @author Mustafa Garip
 */

#include <string>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/io/base64.hpp>

namespace
{
    /// @brief One row of the test vectors of RFC 4648, section 10.
    struct Vector
    {
            const char* bytes; ///< The bytes.
            const char* text;  ///< Their text.
    };

    class Small_Base64 : public ::testing::TestWithParam<Vector>
    {
    };
} // namespace

TEST_P(Small_Base64, TheStandardsVectorsAreWrittenAndRead)
{
    EXPECT_EQ(SushiDSP::base64_of(GetParam().bytes), GetParam().text);
    EXPECT_EQ(SushiDSP::bytes_of_base64(GetParam().text), std::string(GetParam().bytes));
}

INSTANTIATE_TEST_SUITE_P(Rfc4648, Small_Base64,
                         ::testing::Values(Vector{"", ""}, Vector{"f", "Zg=="},
                                           Vector{"fo", "Zm8="}, Vector{"foo", "Zm9v"},
                                           Vector{"foob", "Zm9vYg=="}, Vector{"fooba", "Zm9vYmE="},
                                           Vector{"foobar", "Zm9vYmFy"}));

TEST(Small_Base64Text, EveryByteComesBack)
{
    std::string bytes;
    for (int value = 0; value < 256; ++value)
    {
        bytes.push_back(static_cast<char>(value));
    }

    EXPECT_EQ(SushiDSP::bytes_of_base64(SushiDSP::base64_of(bytes)), bytes);
}

TEST(Small_Base64Text, WhatIsNotBase64IsRefused)
{
    EXPECT_FALSE(SushiDSP::bytes_of_base64("Zg=").has_value());
    EXPECT_FALSE(SushiDSP::bytes_of_base64("Z*==").has_value());
    EXPECT_FALSE(SushiDSP::bytes_of_base64("Z===").has_value());
    EXPECT_FALSE(SushiDSP::bytes_of_base64("Zg==Zg==").has_value());
}
