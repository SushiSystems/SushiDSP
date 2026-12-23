/**************************************************************************/
/* test_session_presets.cpp                                               */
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
 * @file test_session_presets.cpp
 * @brief Checks that a preset is loaded into, and saved from, the selected track.
 * @author Mustafa Garip & Sushi Systems
 */

#include <string>

#include <gtest/gtest.h>

#include "applications/host_gui/rig_products_in_memory_files.hpp"
#include "applications/host_gui/rig_steps.hpp"
#include "session_presets.hpp"

namespace
{
    constexpr const char* K_PEDAL = "sushidsp.tubedreamer";
    constexpr const char* K_PATH = "memory/lead.json";

    /// @brief Holds a session of two tracks with the second one selected.
    class Small_SessionPresets : public TestSupport::RigProductsInMemoryFiles
    {
        protected:
            Small_SessionPresets()
                : session_({48000.0, 64, 2}, catalogue(), files()),
                  presets_(session_, text_files())
            {
                std::string error;
                session_.add_track(error);
                session_.select(1);
            }

            Session session_;
            SessionPresets presets_;
            std::string error_;
    };
} // namespace

TEST_F(Small_SessionPresets, ASavedPresetNamesItsFile)
{
    ASSERT_TRUE(presets_.save(K_PATH, error_)) << error_;

    EXPECT_TRUE(text_files().exists(K_PATH));
    EXPECT_EQ(presets_.path(), K_PATH);
}

TEST_F(Small_SessionPresets, APresetIsLoadedIntoTheSelectedTrackAlone)
{
    TestSupport::append_slot(session_.selected_rig(), K_PEDAL);
    ASSERT_TRUE(presets_.save(K_PATH, error_)) << error_;
    session_.select(0);

    ASSERT_TRUE(presets_.load(K_PATH, error_)) << error_;

    EXPECT_EQ(session_.rig(0).slot_order().size(), 1u);
    EXPECT_EQ(session_.rig(1).slot_order().size(), 1u);
    EXPECT_EQ(presets_.path(), K_PATH);
}

TEST_F(Small_SessionPresets, AMissingPresetIsRefusedWithAReason)
{
    EXPECT_FALSE(presets_.load("memory/none.json", error_));
    EXPECT_NE(error_, "");
}
