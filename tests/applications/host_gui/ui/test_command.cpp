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
#include <optional>
#include <string>

#include <gtest/gtest.h>
#include <imgui.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/command.hpp"

namespace
{
    using ui::Command;

    /// @brief Holds a key, whether Control is held beside it, and its command.
    struct KeyRow
    {
            const char* name;
            ImGuiKey key;
            bool with_control;
            Command command;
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
}

INSTANTIATE_TEST_SUITE_P(
    Rows, Small_CommandKeys,
    ::testing::Values(KeyRow{"Space", ImGuiKey_Space, false, Command::Play},
                      KeyRow{"R", ImGuiKey_R, false, Command::Record},
                      KeyRow{"Home", ImGuiKey_Home, false, Command::Rewind},
                      KeyRow{"L", ImGuiKey_L, false, Command::Loop},
                      KeyRow{"S", ImGuiKey_S, false, Command::Split},
                      KeyRow{"ControlS", ImGuiKey_S, true, Command::Save},
                      KeyRow{"ControlZ", ImGuiKey_Z, true, Command::Undo},
                      KeyRow{"ControlY", ImGuiKey_Y, true, Command::Redo},
                      KeyRow{"ControlD", ImGuiKey_D, true, Command::Duplicate},
                      KeyRow{"ControlC", ImGuiKey_C, true, Command::Copy},
                      KeyRow{"ControlV", ImGuiKey_V, true, Command::Paste},
                      KeyRow{"Delete", ImGuiKey_Delete, false, Command::Remove}),
    [](const ::testing::TestParamInfo<KeyRow>& info)
    {
        return std::string(info.param.name);
    });

TEST_F(Small_Command, AKeyTypedIntoAFieldAsksForNothing)
{
    screen_.click(ui::Vec2{140.0f, 110.0f});

    screen_.press(ImGuiKey_Space);

    EXPECT_FALSE(asked_.has_value());
}

TEST(Small_CommandReach, TheTapeAndTheSaveWorkOnEveryPageAndTheEditsDoNot)
{
    EXPECT_TRUE(ui::works_everywhere(Command::Play));
    EXPECT_TRUE(ui::works_everywhere(Command::Record));
    EXPECT_TRUE(ui::works_everywhere(Command::Save));
    EXPECT_FALSE(ui::works_everywhere(Command::Split));
    EXPECT_FALSE(ui::works_everywhere(Command::Remove));
}
