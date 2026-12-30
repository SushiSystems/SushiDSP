/**************************************************************************/
/* test_part_tile.cpp                                                     */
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
 * @file test_part_tile.cpp
 * @brief Tests the control of one part inside a piece of gear.
 * @author Mustafa Garip
 */

#include <string>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/part_tile.hpp"

namespace
{
    using SushiDSP::Part;
    using SushiDSP::PartKind;

    /// @brief One part's value and how it is written.
    struct Written
    {
            const char* name; ///< The name a failure is reported under.
            PartKind kind;    ///< The part's kind.
            double stock;     ///< The value in the drawing.
            float ratio;      ///< The value over the drawing's.
            const char* text; ///< What is written.
    };

    class Small_PartText : public ::testing::TestWithParam<Written>
    {
    };

    /// @brief Holds one part and the values a person changed.
    class Small_PartTile : public ::testing::Test
    {
        protected:
            Part part_{"v1a.plate_resistor",
                       "V1A",
                       "Plate resistor",
                       PartKind::Resistor,
                       100.0e3,
                       0.25f,
                       4.0f,
                       {}};
            SushiDSP::PartValues values_;
            TestSupport::InMemoryScreen screen_{[this](const ui::Canvas& canvas)
                                                {
                                                    ui::part_tile(canvas, part_, values_);
                                                }};
    };

    constexpr ui::Vec2 K_KNOB{22.0f, 23.0f};
} // namespace

TEST_P(Small_PartText, AValueIsWrittenAsADrawingWritesIt)
{
    const Written& row = GetParam();
    const Part part{"id", "group", "label", row.kind, row.stock, 0.1f, 10.0f, {}};

    EXPECT_EQ(ui::part_text(part, row.ratio), row.text);
}

INSTANTIATE_TEST_SUITE_P(
    Rows, Small_PartText,
    ::testing::Values(Written{"kilohms", PartKind::Resistor, 100.0e3, 1.0f, "100k"},
                      Written{"megohms", PartKind::Potentiometer, 1.0e6, 0.5f, "500k"},
                      Written{"ohms", PartKind::Resistor, 820.0, 1.0f, "820"},
                      Written{"nanofarads", PartKind::Capacitor, 4.7e-9, 1.0f, "4.7 nF"},
                      Written{"microfarads", PartKind::Capacitor, 22.0e-6, 1.0f, "22 uF"},
                      Written{"picofarads", PartKind::Capacitor, 470.0e-12, 1.0f, "470 pF"},
                      Written{"volts", PartKind::Voltage, 360.0, 0.5f, "180 V"},
                      Written{"kilohertz", PartKind::Frequency, 6800.0, 1.0f, "6.8 kHz"},
                      Written{"amount", PartKind::Amount, 1.7, 1.0f, "1.7"}),
    [](const auto& row)
    {
        return std::string(row.param.name);
    });

TEST(Small_PartTileText, AChoiceIsWrittenByItsName)
{
    const Part part{"id", "group", "label", PartKind::Choice, 0.0, 0.0f, 1.0f, {"12AX7", "12AT7"}};

    EXPECT_EQ(ui::part_text(part, 1.0f), "12AT7");
}

TEST_F(Small_PartTile, AnUntouchedPartShowsTheDrawing)
{
    EXPECT_TRUE(screen_.shows("Plate resistor"));
    EXPECT_TRUE(screen_.shows("100k"));
    EXPECT_TRUE(values_.empty());
}

TEST_F(Small_PartTile, TurningTheKnobKeepsTheRatio)
{
    screen_.drag(K_KNOB, {K_KNOB.x, K_KNOB.y - 20.0f});

    ASSERT_EQ(values_.count(part_.id), 1u);
    EXPECT_GT(values_.at(part_.id), 1.0f);
}

TEST(Small_PartTileText, ATypedValueIsReadOverTheDrawingsAndHeldInsideTheRange)
{
    const Part part{"id", "group", "label", PartKind::Resistor, 100.0e3, 0.25f, 4.0f, {}};

    EXPECT_FLOAT_EQ(ui::typed_part(part, "47k").value(), 0.47f);
    EXPECT_FLOAT_EQ(ui::typed_part(part, "10M").value(), 4.0f);
    EXPECT_FALSE(ui::typed_part(part, "big").has_value());
}

TEST_F(Small_PartTile, ADoubleClickOnTheNumberTakesAnExactValue)
{
    screen_.double_click(screen_.place_of("100k"));

    screen_.type("220k");
    screen_.press(ImGuiKey_Enter);

    ASSERT_EQ(values_.count(part_.id), 1u);
    EXPECT_FLOAT_EQ(values_.at(part_.id), 2.2f);
}

TEST_F(Small_PartTile, ADoubleClickPutsTheDrawingsValueBack)
{
    values_[part_.id] = 2.0f;
    screen_.show();

    screen_.double_click(K_KNOB);

    EXPECT_TRUE(values_.empty());
}

TEST_F(Small_PartTile, AChoiceIsTakenFromItsMenu)
{
    part_ = {"v1.tube", "V1", "Tube", PartKind::Choice, 0.0, 0.0f, 1.0f, {"12AX7", "12AT7"}};
    screen_.show();
    screen_.click(K_KNOB);

    screen_.click("12AT7");

    ASSERT_EQ(values_.count("v1.tube"), 1u);
    EXPECT_FLOAT_EQ(values_.at("v1.tube"), 1.0f);
}
