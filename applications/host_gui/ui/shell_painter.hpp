/**************************************************************************/
/* shell_painter.hpp                                                      */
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
 * @file shell_painter.hpp
 * @brief Declares the drawing of a room's floor, walls and what covers them.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <SushiDSP/nodes/room/room_scene.hpp>

#include "ui/scene_painter.hpp"

namespace ui
{
    /// @brief Draws the floor and the walls the camera looks at from inside; the walls between the
    /// camera and the room are left away.
    /// @param joints False leaves the joints of the materials out, for a small picture.
    void paint_shell(ScenePainter& painter, const SushiDSP::room::RoomScene& shell, bool joints);
} // namespace ui
