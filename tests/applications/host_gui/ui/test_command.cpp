/**************************************************************************/
/* test_command.cpp                                                       */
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
 * @file test_command.cpp
 * @brief Tests which command each key of the recorder asks for.
 * @author Mustafa Garip & Sushi Systems
 */

#include <array>
#include <cstddef>
#include <optional>
#include <set>
#include <string>

#include <gtest/gtest.h>
#include <imgui.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/command.hpp"

namespace
{
    using ui::Command;

    /// @brief Holds a key, whether Control is held beside it, its command and how a menu writes it.
    struct KeyRow
    {
            const char* name;
            ImGuiKey key;
            bool with_control;
            Command command;
            const char* written;
    };

    /// @brief Notes the last command a key asked for.
    class Small_Command : public ::testing::Test
    {
        protected:
            /// @brief Presses a key, with Control held when its row says so.
            void press(const KeyRow& row)
            {
                if (row.with_control)
                {
                    screen_.hold(ImGuiMod_Ctrl);
                }
                screen_.press(row.key);
            }

            /// @brief Draws a field to type in and reads the keys.
            void draw()
            {
                ImGui::SetCursorPos(ImVec2(100.0f, 100.0f));
                ImGui::InputText("##field", text_.data(), text_.size());
                const std::optional<Command> pressed = ui::pressed_command();
                asked_ = pressed.has_value() ? pressed : asked_;
            }

            std::array<char, 32> text_{};
            std::optional<Command> asked_;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas&)
                {
                    draw();
                }};
    };

    class Small_CommandKeys : public Small_Command, public ::testing::WithParamInterface<KeyRow>
    {
    };
} // namespace

TEST_P(Small_CommandKeys, AKeyAsksForItsCommand)
{
    press(GetParam());

    EXPECT_EQ(asked_, std::optional<Command>(GetParam().command));
    EXPECT_STREQ(ui::key_of(GetParam().command), GetParam().written);
}

INSTANTIATE_TEST_SUITE_P(
    Rows, Small_CommandKeys,
    ::testing::Values(KeyRow{"Space", ImGuiKey_Space, false, Command::Play, "Space"},
                      KeyRow{"R", ImGuiKey_R, false, Command::Record, "R"},
                      KeyRow{"Home", ImGuiKey_Home, false, Command::Rewind, "Home"},
                      KeyRow{"L", ImGuiKey_L, false, Command::Loop, "L"},
                      KeyRow{"S", ImGuiKey_S, false, Command::Split, "S"},
                      KeyRow{"ControlN", ImGuiKey_N, true, Command::NewProject, "Ctrl+N"},
                      KeyRow{"ControlO", ImGuiKey_O, true, Command::Open, "Ctrl+O"},
                      KeyRow{"ControlS", ImGuiKey_S, true, Command::Save, "Ctrl+S"},
                      KeyRow{"ControlZ", ImGuiKey_Z, true, Command::Undo, "Ctrl+Z"},
                      KeyRow{"ControlY", ImGuiKey_Y, true, Command::Redo, "Ctrl+Y"},
                      KeyRow{"ControlD", ImGuiKey_D, true, Command::Duplicate, "Ctrl+D"},
                      KeyRow{"ControlX", ImGuiKey_X, true, Command::Cut, "Ctrl+X"},
                      KeyRow{"ControlC", ImGuiKey_C, true, Command::Copy, "Ctrl+C"},
                      KeyRow{"ControlV", ImGuiKey_V, true, Command::Paste, "Ctrl+V"},
                      KeyRow{"ControlA", ImGuiKey_A, true, Command::SelectAll, "Ctrl+A"},
                      KeyRow{"ControlT", ImGuiKey_T, true, Command::AddTrack, "Ctrl+T"},
                      KeyRow{"Delete", ImGuiKey_Delete, false, Command::Remove, "Delete"}),
    [](const ::testing::TestParamInfo<KeyRow>& info)
    {
        return std::string(info.param.name);
    });

TEST(Small_CommandNames, ATipCarriesTheKeyOfACommandThatHasOne)
{
    EXPECT_EQ(ui::with_key("Record", Command::Record), "Record (R)");
    EXPECT_EQ(ui::with_key("Mute this track", Command::Mute), "Mute this track");
}

TEST_F(Small_Command, AKeyTypedIntoAFieldAsksForNothing)
{
    screen_.click(ui::Vec2{140.0f, 110.0f});

    screen_.press(ImGuiKey_Space);

    EXPECT_FALSE(asked_.has_value());
}

TEST_F(Small_Command, ShiftBesideControlSavesToAnotherFile)
{
    screen_.hold(ImGuiMod_Shift);
    screen_.hold(ImGuiMod_Ctrl);

    screen_.press(ImGuiKey_S);

    EXPECT_EQ(asked_, std::optional<Command>(Command::SaveAs));
}

TEST(Small_CommandReach, EveryCommandHasANameOfItsOwn)
{
    std::set<std::string> names;
    for (std::size_t index = 0; index < ui::K_COMMAND_COUNT; ++index)
    {
        names.insert(ui::name_of(static_cast<Command>(index)));
    }

    EXPECT_EQ(names.size(), ui::K_COMMAND_COUNT);
    EXPECT_EQ(names.count(""), 0u);
}

TEST(Small_CommandReach, TheTapeAndTheSaveWorkOnEveryPageAndTheEditsDoNot)
{
    EXPECT_TRUE(ui::works_everywhere(Command::Play));
    EXPECT_TRUE(ui::works_everywhere(Command::Record));
    EXPECT_TRUE(ui::works_everywhere(Command::Save));
    EXPECT_FALSE(ui::works_everywhere(Command::Split));
    EXPECT_FALSE(ui::works_everywhere(Command::Remove));
}
