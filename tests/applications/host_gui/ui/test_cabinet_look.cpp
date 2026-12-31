/**************************************************************************/
/* test_cabinet_look.cpp                                                  */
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
 * @file test_cabinet_look.cpp
 * @brief Checks how the cabinets of a chain are dressed.
 * @author Mustafa Garip
 */

#include <string>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/edited_rig.hpp"
#include "ui/cabinet_finish.hpp"
#include "ui/cabinet_look.hpp"
#include "ui/panel_library.hpp"

namespace
{
    /// @brief Holds the starter rig, whose cabinet has no covering of its own.
    class Small_CabinetLook : public TestSupport::EditedRig
    {
        protected:
            /// @brief Returns how the cabinet looks.
            ui::CabinetLook look() const
            {
                return ui::look_of(rig_, chain_.topology(), rig_, slot_in(StageKind::Cabinet));
            }

            /// @brief Returns the color of the box of the amplifier in the chain.
            ui::Color amplifier_body() const
            {
                return ui::panel_for(rig_.descriptor_id(slot_in(StageKind::Amplifier)))->skin.body;
            }
    };
} // namespace

TEST_F(Small_CabinetLook, ACabinetIsDressedLikeItsAmplifierWhichStandsOnIt)
{
    EXPECT_EQ(look().dress.body, amplifier_body());
    EXPECT_TRUE(look().head);
}

TEST_F(Small_CabinetLook, ACoveringChangesTheCabinetAndNotTheHeadOnIt)
{
    SushiDSP::CabinetDesign design = rig_.cabinet_design(slot_in(StageKind::Cabinet));
    design.finish = "tweed";
    std::string reason;
    ASSERT_TRUE(rig_.set_cabinet_design(slot_in(StageKind::Cabinet), design, reason)) << reason;

    const ui::CabinetLook seen = look();

    EXPECT_EQ(seen.dress.body, ui::skin_of("tweed", seen.head_dress).body);
    EXPECT_EQ(seen.head_dress.body, amplifier_body());
}

TEST_F(Small_CabinetLook, WithoutAnAmplifierNoHeadStandsOnTheCabinet)
{
    chain_.remove(slot_in(StageKind::Amplifier));

    EXPECT_FALSE(look().head);
}
