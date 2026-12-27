/**************************************************************************/
/* panel_switches.hpp                                                     */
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
 * @file panel_switches.hpp
 * @brief Declares the drawings of a plate's levers, buttons, jacks, lamps and pull collars.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <string>

#include "ui/canvas.hpp"
#include "ui/geometry.hpp"
#include "ui/panel_library.hpp"

namespace ui
{
    /// @brief Returns where a lever's tip stands at a step.
    /// @param area The lever's way.
    /// @param steps How many positions it has, two or more.
    Vec2 lever_tip(const Rect& area, StepWay way, int steps, int step) noexcept;

    /// @brief Returns the step of a lever a point is beside.
    int step_beside(const Rect& area, StepWay way, int steps, Vec2 point) noexcept;

    /// @brief Draws a bat-handle lever on its nut.
    void draw_lever(const Canvas& canvas, const Rect& area, Vec2 tip);

    /// @brief Draws a square push button.
    /// @param in True while it is pushed in, which lights it.
    void draw_push_button(const Canvas& canvas, const Rect& area, bool in);

    /// @brief Draws an input jack.
    /// @param plugged True while the cable is in it.
    void draw_jack(const Canvas& canvas, Vec2 centre, float radius, bool plugged);

    /// @brief Draws a jewel lamp in its bezel.
    void draw_lamp(const Canvas& canvas, Vec2 centre, float radius, bool lit);

    /// @brief Draws the collar a knob is pulled out by, with its word on it.
    /// @param out True while the knob is pulled out, which lights the collar.
    void draw_pull(const Canvas& canvas, const Rect& area, bool out, const std::string& word,
                   Color ink);
} // namespace ui
