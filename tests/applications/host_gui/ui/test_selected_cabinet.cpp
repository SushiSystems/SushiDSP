/**************************************************************************/
/* test_selected_cabinet.cpp                                              */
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
 * @file test_selected_cabinet.cpp
 * @brief Checks that the selected slot counts as a cabinet only when it is one.
 * @author Mustafa Garip & Sushi Systems
 */

#include <optional>
#include <vector>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/edited_rig.hpp"
#include "ui/selected_cabinet.hpp"

namespace
{
    class Small_SelectedCabinet : public TestSupport::EditedRig
    {
        protected:
            /// @brief Returns the first slot of a stage of the first lane.
            ui::SlotId first_of(StageKind kind) const
            {
                return editor_.topology().stage({kind, 0}).at(0);
            }
    };
} // namespace

TEST_F(Small_SelectedCabinet, ACabinetIsGivenWithItsLane)
{
    editor_.select(first_of(StageKind::Cabinet));

    const std::optional<ui::SelectedCabinet> cabinet = ui::selected_cabinet(editor_);

    ASSERT_TRUE(cabinet.has_value());
    EXPECT_EQ(cabinet->slot, first_of(StageKind::Cabinet));
    EXPECT_EQ(cabinet->lane, 0u);
}

TEST_F(Small_SelectedCabinet, AnAmplifierAndNothingAreNoCabinet)
{
    editor_.select(first_of(StageKind::Amplifier));
    EXPECT_FALSE(ui::selected_cabinet(editor_).has_value());

    editor_.select(std::nullopt);
    EXPECT_FALSE(ui::selected_cabinet(editor_).has_value());
}
