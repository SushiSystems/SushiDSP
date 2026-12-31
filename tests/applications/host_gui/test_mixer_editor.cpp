/**************************************************************************/
/* test_mixer_editor.cpp                                                  */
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
 * @file test_mixer_editor.cpp
 * @brief Tests the strips of a rig and the edits of them.
 * @author Mustafa Garip & Sushi Systems
 */

#include <algorithm>
#include <cstddef>
#include <vector>

#include <gtest/gtest.h>

#include "applications/host_gui/ui/edited_rig.hpp"
#include "mixer_editor.hpp"

namespace
{
    /// @brief Holds the starter rig, whose rooms and direct path are switched off.
    class Small_MixerEditor : public TestSupport::EditedRig
    {
        protected:
            /// @brief Returns the strip of the room's listener.
            SlotId listener() const
            {
                return *editor_.hidden().rooms.at(0).listener_strip;
            }
    };
} // namespace

TEST_F(Small_MixerEditor, AStripIsSwitchedOnAndOffAgain)
{
    const bool before = mixer_.is_switched_off(listener());

    mixer_.set_switched_off(listener(), false);
    const bool on = mixer_.is_switched_off(listener());
    mixer_.set_switched_off(listener(), true);

    EXPECT_TRUE(before);
    EXPECT_FALSE(on);
    EXPECT_TRUE(mixer_.is_switched_off(listener()));
}

TEST_F(Small_MixerEditor, AChainWithoutGearHasNoStrips)
{
    const bool had_strips = !mixer_.strips().empty();

    chain_.remove(slot_in(StageKind::Cabinet));
    chain_.remove(slot_in(StageKind::Amplifier));
    chain_.remove(slot_in(StageKind::Preamp));

    EXPECT_TRUE(had_strips);
    EXPECT_TRUE(mixer_.strips().empty());
}

TEST_F(Small_MixerEditor, ARemovedMicrophoneLeavesItsRoom)
{
    const SlotId added = rooms_.add_microphone(0).value();
    const std::size_t before = rooms_.room(0).microphones().size();

    mixer_.remove_microphone(added);

    EXPECT_EQ(rooms_.room(0).microphones().size(), before - 1);
    EXPECT_EQ(rooms_.room(0).find_microphone(added), nullptr);
}

TEST_F(Small_MixerEditor, ASlotThatIsNoMicrophoneIsNotRemovedAsOne)
{
    mixer_.remove_microphone(slot_in(StageKind::Amplifier));

    EXPECT_NE(chain_.error(), "");
    EXPECT_EQ(chain_.topology().stage({StageKind::Amplifier, 0}).size(), 1u);
}
