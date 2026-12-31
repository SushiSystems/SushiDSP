/**************************************************************************/
/* test_rig_editor.cpp                                                    */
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
 * @file test_rig_editor.cpp
 * @brief Checks the edits a person makes to a rig and what a refused one leaves behind.
 * @author Mustafa Garip & Sushi Systems
 */

#include <optional>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/edited_rig.hpp"
#include "rig_editor.hpp"

namespace
{
    /// @brief Holds the editor over a rig with the starter gear.
    class Small_RigEditor : public TestSupport::EditedRig
    {

    };
} // namespace

TEST_F(Small_RigEditor, AnotherEditorOpensTheRigWithTheSameChain)
{
    chain_.set_chain_type(ChainType::TwoWay);
    rooms_.move_cabinet(1, 1);

    RigEditor fresh("no such file");
    fresh.open(rig_);

    EXPECT_EQ(fresh.chain().topology().chain_type(), ChainType::TwoWay);
    EXPECT_EQ(fresh.chain().topology().active_slots(), chain_.topology().active_slots());
    EXPECT_EQ(fresh.chain().topology().cabinet_room(1), 1u);
}

TEST_F(Small_RigEditor, ARigOpenedAnewHasNothingSelectedAndNoQuestionOpen)
{
    chain_.exchange(slot_in(StageKind::Amplifier), gear("sushidsp.amp5051"));
    chain_.select(slot_in(StageKind::Preamp));
    const bool asked = cabinets_.cabinet_offer().has_value();

    editor_.open(rig_);

    // A chain without a chosen slot names its first amplifier.
    EXPECT_EQ(chain_.selected(), slot_in(StageKind::Amplifier));
    EXPECT_TRUE(asked);
    EXPECT_FALSE(cabinets_.cabinet_offer().has_value());
}

TEST_F(Small_RigEditor, ARefusalOfOneOfItsPartsIsReadFromTheChain)
{
    rooms_.move_cabinet(0, 7);

    EXPECT_NE(chain_.error(), "");
}
