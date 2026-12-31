/**************************************************************************/
/* test_number_text.cpp                                                   */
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
 * @file test_number_text.cpp
 * @brief Checks how a value is written and how a typed one is read back.
 * @author Mustafa Garip
 */

#include <optional>
#include <string>

#include <gtest/gtest.h>

#include "ui/number_text.hpp"

namespace
{
    using SushiDSP::ParameterDescriptor;
    using SushiDSP::ParamKind;

    constexpr const char* K_MODES[] = {"Digital", "Analog", "Tape"};

    constexpr ParameterDescriptor K_DRIVE = {"drive", "Drive",           0.0f, 1.0f,
                                             0.5f,    ParamKind::Linear, ""};
    constexpr ParameterDescriptor K_LEVEL = {
        "level", "Level", -24.0f, 24.0f, 0.0f, ParamKind::Decibel, "dB"};
    constexpr ParameterDescriptor K_WIDTH = {"width", "Width",           0.2f, 1.2f,
                                             0.75f,   ParamKind::Linear, "m"};
    constexpr ParameterDescriptor K_MODE = {"mode", "Mode", 0.0f, 2.0f, 0.0f, ParamKind::Choice,
                                            "",     K_MODES};
    constexpr ParameterDescriptor K_PAN = {"pan", "Pan", -1.0f, 1.0f, 0.0f, ParamKind::Linear, ""};

    /// @brief One text a person types and the number it means.
    struct Typed
    {
            const char* name; ///< The name a failure is reported under.
            const char* text; ///< The text.
            const char* unit; ///< The unit the number may carry.
            double number;    ///< The number it means.
    };

    class Small_NumberIn : public ::testing::TestWithParam<Typed>
    {
    };

    class Small_NoNumber : public ::testing::TestWithParam<const char*>
    {
    };
} // namespace

TEST_P(Small_NumberIn, ATypedNumberIsReadAsADrawingWritesIt)
{
    const std::optional<double> number = ui::number_in(GetParam().text, GetParam().unit);

    ASSERT_TRUE(number.has_value());
    EXPECT_DOUBLE_EQ(*number, GetParam().number);
}

INSTANTIATE_TEST_SUITE_P(
    Rows, Small_NumberIn,
    ::testing::Values(Typed{"plain", "12", "", 12.0}, Typed{"comma", "1,5", "", 1.5},
                      Typed{"negative", " -3 dB ", "dB", -3.0},
                      Typed{"kilo", "4.7k", "", 4.7e3}, Typed{"letter_as_point", "4k7", "", 4.7e3},
                      Typed{"kilo_with_unit", "6.8 kHz", "Hz", 6.8e3},
                      Typed{"nano_with_unit", "47 nF", "F", 47.0e-9},
                      Typed{"start_of_the_unit", "250 m", "ms", 250.0},
                      Typed{"unit_in_small_letters", "80hz", "Hz", 80.0}),
    [](const auto& row)
    {
        return std::string(row.param.name);
    });

TEST_P(Small_NoNumber, ATextThatIsNoNumberIsRefused)
{
    EXPECT_FALSE(ui::number_in(GetParam(), "Hz").has_value());
}

INSTANTIATE_TEST_SUITE_P(Rows, Small_NoNumber,
                         ::testing::Values("", "loud", "-", "12 apples", "4k7x", "k5"));

TEST(Small_ValueText, AChoiceIsNamedByItsWord)
{
    EXPECT_EQ(ui::value_text(K_MODE, 1.0f), "Analog");
}

TEST(Small_ValueText, AChoiceWithoutWordsIsCountedFromOne)
{
    ParameterDescriptor bare = K_MODE;
    bare.choice_names = nullptr;

    EXPECT_EQ(ui::value_text(bare, 1.0f), "2");
}

TEST(Small_ValueText, ALevelCarriesItsSignAndItsUnit)
{
    EXPECT_EQ(ui::value_text(K_LEVEL, 3.0f), "+3.0 dB");
}

TEST(Small_ValueText, ALengthReadsToTheCentimetre)
{
    EXPECT_EQ(ui::value_text(K_WIDTH, 0.76f), "0.76 m");
}

TEST(Small_ValueText, APlainControlReadsFromZeroToTen)
{
    EXPECT_EQ(ui::value_text(K_DRIVE, 0.75f), "7.5");
}

TEST(Small_TypedValue, APlainControlIsTypedFromZeroToTen)
{
    EXPECT_FLOAT_EQ(ui::typed_value(K_DRIVE, "7.5").value(), 0.75f);
}

TEST(Small_TypedValue, AValuePastTheRangeStopsAtItsEnd)
{
    EXPECT_FLOAT_EQ(ui::typed_value(K_LEVEL, "90 dB").value(), 24.0f);
}

TEST(Small_TypedValue, AChoiceIsNotTyped)
{
    EXPECT_FALSE(ui::typed_value(K_MODE, "1").has_value());
}

TEST(Small_PanText, ABalanceIsWrittenByItsSide)
{
    EXPECT_EQ(ui::pan_text(K_PAN, -0.3f), "30 L");
    EXPECT_EQ(ui::pan_text(K_PAN, 0.0f), "C");
    EXPECT_EQ(ui::pan_text(K_PAN, 1.0f), "100 R");
}

TEST(Small_PanText, ATypedBalanceIsReadByItsSideOrItsSign)
{
    EXPECT_FLOAT_EQ(ui::typed_pan(K_PAN, "30 L").value(), -0.3f);
    EXPECT_FLOAT_EQ(ui::typed_pan(K_PAN, "30r").value(), 0.3f);
    EXPECT_FLOAT_EQ(ui::typed_pan(K_PAN, "-20").value(), -0.2f);
    EXPECT_FLOAT_EQ(ui::typed_pan(K_PAN, "C").value(), 0.0f);
    EXPECT_FALSE(ui::typed_pan(K_PAN, "left").has_value());
}
