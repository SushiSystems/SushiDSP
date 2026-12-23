/**************************************************************************/
/* studio_tools.hpp                                                       */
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
 * @file studio_tools.hpp
 * @brief Declares the buttons over the studio.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include "room_edits.hpp"
#include "ui/canvas.hpp"
#include "ui/studio_selection.hpp"
#include "ui/studio_stage.hpp"

namespace ui
{
    /// @brief Draws the buttons that choose the rooms on show, move one into a shipped room, add
    /// furniture and microphones, bring the camera back and open the inspector.
    /// @param width The width of the view under them.
    void draw_studio_tools(const Canvas& canvas, float width, StudioStage& stage,
                           StudioSelection& selection, RoomEdits& rooms, bool& inspector_open);
} // namespace ui
