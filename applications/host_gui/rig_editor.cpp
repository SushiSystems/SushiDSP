/**************************************************************************/
/* rig_editor.cpp                                                         */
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
 * @file rig_editor.cpp
 * @brief Implements the edits a person makes to a rig.
 * @author Mustafa Garip & Sushi Systems
 */

#include "rig_editor.hpp"

#include <optional>
#include <utility>

RigEditor::RigEditor(std::string default_cabinet_path, const SushiDSP::host::AudioFiles& files)
    : cabinets_(open_, std::move(default_cabinet_path), files), chain_(open_, cabinets_),
      rooms_(open_), mixer_(open_)
{

}

std::string RigEditor::open(RigController& rig)
{
    chain_.select(std::nullopt);
    cabinets_.keep_cabinet();
    return open_.open(rig);
}

void RigEditor::place_starter_gear()
{
    chain_.place_starter_gear();
}

const HiddenSlots& RigEditor::hidden() const noexcept
{
    return open_.hidden();
}

ChainEdits& RigEditor::chain() noexcept
{
    return chain_;
}

CabinetOffers& RigEditor::cabinets() noexcept
{
    return cabinets_;
}

RoomEdits& RigEditor::rooms() noexcept
{
    return rooms_;
}

MixerDesk& RigEditor::mixer() noexcept
{
    return mixer_;
}
