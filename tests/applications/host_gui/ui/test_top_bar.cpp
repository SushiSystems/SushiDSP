/**************************************************************************/
/* test_top_bar.cpp                                                       */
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
 * @file test_top_bar.cpp
 * @brief Checks how presets are chosen and saved, and what the buttons open.
 * @author Mustafa Garip & Sushi Systems
 */

#include <optional>
#include <string>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/top_bar.hpp"

namespace
{
    /// @brief Keeps the paths a rig was loaded from and saved to.
    class RecordedPresets final : public RigPresets
    {
        public:
            std::string path() const override
            {
                return loaded;
            }

            bool load(const std::string& path, std::string& error_out) override
            {
                error_out = refusal;
                loaded = refusal.empty() ? path : loaded;
                return refusal.empty();
            }

            bool save(const std::string& path, std::string&) override
            {
                saved = path;
                return true;
            }

            std::string loaded;  ///< Holds the last preset loaded.
            std::string saved;   ///< Holds the last path saved to.
            std::string refusal; ///< Holds why the next load is refused.
    };

    /// @brief The middle of the button that changes the look.
    constexpr ui::Vec2 K_LOOK{1358.0f, 26.0f};

    /// @brief Holds the bar over a folder of two presets.
    class Small_TopBar : public ::testing::Test
    {
        protected:
            Small_TopBar() : folder_(::testing::TempDir())
            {
                source_.add_directory(folder_, {{"Clean.json", false}, {"Lead.json", false}});
                library_.refresh();
            }

            std::string folder_;
            ui::InMemoryDirectorySource source_;
            PresetLibrary library_{folder_, source_};
            RecordedPresets rig_;
            ui::Notice notice_;
            bool settings_open_ = false;
            ui::TopBar bar_;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas& canvas)
                {
                    bar_.draw(canvas, 1440.0f,
                              {&rig_, library_, notice_, "48 kHz", settings_open_});
                    notice_.draw(canvas, {720.0f, 400.0f}, 900.0f);
                }};
    };
} // namespace

TEST_F(Small_TopBar, APresetChosenInTheListIsLoaded)
{
    screen_.click("Unsaved rig");

    screen_.click("Lead");

    EXPECT_EQ(rig_.loaded, library_.path_of("Lead"));
}

TEST_F(Small_TopBar, TheLowerStepLoadsTheNextPreset)
{
    rig_.loaded = library_.path_of("Clean");

    screen_.click(ui::Vec2{302.0f, 36.0f});

    EXPECT_EQ(rig_.loaded, library_.path_of("Lead"));
}

TEST_F(Small_TopBar, ARefusedPresetSaysWhy)
{
    rig_.refusal = "a newer format";
    screen_.click("Unsaved rig");

    screen_.click("Lead");

    EXPECT_TRUE(screen_.shows("a newer format"));
}

TEST_F(Small_TopBar, ANameTypedAndEnteredSavesTheRigUnderIt)
{
    screen_.click(ui::Vec2{344.0f, 26.0f});
    screen_.type("Crunch");

    screen_.press(ImGuiKey_Enter);

    EXPECT_EQ(rig_.saved, library_.path_of("Crunch"));
}

TEST_F(Small_TopBar, ANameThatIsNoFileNameSavesNothing)
{
    screen_.click(ui::Vec2{344.0f, 26.0f});
    screen_.type("a/b");

    screen_.press(ImGuiKey_Enter);

    EXPECT_EQ(rig_.saved, "");
}

TEST_F(Small_TopBar, TheLookButtonWearsTheOtherLookAndGoesBack)
{
    screen_.click(K_LOOK);
    const ui::ThemeKind after_one = ui::theme();

    screen_.click(K_LOOK);

    EXPECT_EQ(after_one, ui::ThemeKind::Hinoki);
    EXPECT_EQ(ui::theme(), ui::ThemeKind::Urushi);
}

TEST_F(Small_TopBar, TheSettingsButtonOpensTheSettings)
{
    screen_.click(ui::Vec2{1406.0f, 26.0f});

    EXPECT_TRUE(settings_open_);
}
