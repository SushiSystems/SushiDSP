/**************************************************************************/
/* mixer_editor.cpp                                                       */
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
 * @file mixer_editor.cpp
 * @brief Implements the strips of the rig that is open and the edits of them.
 * @author Mustafa Garip & Sushi Systems
 */

#include "mixer_editor.hpp"

MixerEditor::MixerEditor(OpenRig& rig) : open_(rig)
{
}

std::vector<ui::MixerGroup> MixerEditor::strips() const
{
    return ui::mixer_groups(open_.topology(), open_.hidden());
}

bool MixerEditor::is_switched_off(SlotId slot) const
{
    return open_.rig().is_switched_off(slot);
}

void MixerEditor::set_switched_off(SlotId slot, bool switched_off)
{
    open_.attempt(
        [&]
        {
            open_.rig().set_switched_off(slot, switched_off);
        });
}

float MixerEditor::take_strip_peak(SlotId strip)
{
    return open_.rig().take_peak(strip);
}

void MixerEditor::remove_microphone(SlotId microphone)
{
    open_.attempt(
        [&]
        {
            open_.remove_microphone(microphone);
        });
}

void MixerEditor::rewire()
{
    open_.attempt(
        [&]
        {
            open_.rewire();
        });
}
