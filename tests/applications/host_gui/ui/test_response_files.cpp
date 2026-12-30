/**************************************************************************/
/* test_response_files.cpp                                                */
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
 * @file test_response_files.cpp
 * @brief Tests the file window that reads a cabinet's responses and writes the cabinet.
 * @author Mustafa Garip
 */

#include <string>

#include <gtest/gtest.h>

#include "applications/host_gui/rig_products_in_memory_files.hpp"
#include "applications/host_gui/rig_steps.hpp"
#include "applications/host_gui/ui/in_memory_screen.hpp"
#include "ui/response_files.hpp"

namespace
{
    /// @brief Holds the window over a cabinet and one file it can read.
    class Small_ResponseFiles : public TestSupport::RigProductsInMemoryRoomFiles
    {
        protected:
            Small_ResponseFiles()
                : rig_(rig({48000.0, 64, 1})),
                  cabinet_(TestSupport::append_slot(rig_, "sushidsp.cabinet"))
            {
                add_wav("edge.wav", {0.5f, 0.25f}, 48000.0);
            }

            RigController rig_;
            RigController::SlotId cabinet_;
            SushiDSP::CabinetDesign design_;
            std::string refusal_;
            ui::ResponseFiles window_{"no such folder"};
            TestSupport::InMemoryScreen screen_{[this](const ui::Canvas&)
                                                {
                                                    window_.draw(rig_, design_, refusal_);
                                                }};
    };
} // namespace

TEST_F(Small_ResponseFiles, AFileIsAddedBehindTheOthers)
{
    EXPECT_EQ(ui::ResponseFiles::add(rig_, cabinet_, "memory/edge.wav"), "");

    ASSERT_EQ(rig_.cabinet_design(cabinet_).responses.size(), 1u);
    EXPECT_EQ(rig_.cabinet_design(cabinet_).responses[0].file, "memory/edge.wav");
}

TEST_F(Small_ResponseFiles, AFileThatIsNotThereIsRefused)
{
    EXPECT_NE(ui::ResponseFiles::add(rig_, cabinet_, "memory/none.wav"), "");

    EXPECT_TRUE(rig_.cabinet_design(cabinet_).responses.empty());
}

TEST_F(Small_ResponseFiles, TheFolderIsTheOneOfTheLastChoiceOnceThereIsOne)
{
    const std::string before = window_.folder(rig_);

    rig_.set_ir_folder("my responses");

    EXPECT_EQ(before, "no such folder");
    EXPECT_EQ(window_.folder(rig_), "my responses");
}

TEST_F(Small_ResponseFiles, TheWindowSaysWhatItAsksForUntilItIsClosed)
{
    window_.ask_to_export(rig_);
    screen_.show();
    const bool asked = screen_.shows("Export the cabinet");

    window_.close();
    screen_.show();

    EXPECT_TRUE(asked);
    EXPECT_FALSE(screen_.shows("Export the cabinet"));
}
