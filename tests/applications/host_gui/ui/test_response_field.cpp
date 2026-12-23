/**************************************************************************/
/* test_response_field.cpp                                                */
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
 * @file test_response_field.cpp
 * @brief Checks what the field says about a cabinet's impulse response.
 * @author Mustafa Garip & Sushi Systems
 */

#include <string>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/response_field.hpp"

namespace
{
    /// @brief Keeps one cabinet's response and the folder it was chosen in.
    class OneResponse final : public CabinetResponses
    {
        public:
            std::string cabinet_path(ui::SlotId) const override
            {
                return path;
            }

            bool set_cabinet(ui::SlotId, const std::string& chosen, std::string&) override
            {
                path = chosen;
                return true;
            }

            std::string ir_folder() const override
            {
                return folder;
            }

            void set_ir_folder(const std::string& chosen) override
            {
                folder = chosen;
            }

            std::string path;   ///< Holds the response's file.
            std::string folder; ///< Holds the folder.
    };

    /// @brief Holds the field of cabinet 3.
    class Small_ResponseField : public ::testing::Test
    {
        protected:
            OneResponse responses_;
            ui::ResponseField field_;
            TestSupport::InMemoryScreen screen_{
                [this](const ui::Canvas&)
                {
                    field_.draw(responses_, 3, "no such folder");
                }};
    };
} // namespace

TEST_F(Small_ResponseField, ACabinetWithoutAResponseIsSaidToPlayRaw)
{
    EXPECT_TRUE(screen_.shows("Raw: the amplifier plays straight through."));
}

TEST_F(Small_ResponseField, AResponseIsNamedByItsFile)
{
    responses_.path = "somewhere/else/open_back.wav";

    screen_.show();

    EXPECT_TRUE(screen_.shows("open_back.wav"));
    EXPECT_FALSE(screen_.shows("somewhere"));
}

TEST_F(Small_ResponseField, AClickOpensTheFolderTheResponsesAreIn)
{
    responses_.folder = "my responses";

    screen_.click("Choose a response...");

    EXPECT_TRUE(screen_.shows("Impulse response"));
    EXPECT_TRUE(screen_.shows("my responses"));
}
