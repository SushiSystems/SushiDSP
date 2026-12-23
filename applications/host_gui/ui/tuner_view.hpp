/**************************************************************************/
/* tuner_view.hpp                                                         */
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
 * @file tuner_view.hpp
 * @brief Declares the tuner's page.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include "tuner.hpp"
#include "ui/canvas.hpp"
#include "ui/page.hpp"

namespace ui
{
    /// @brief Draws the note played, a needle for how far it is from the pitch and the switch
    /// that silences the rig while it is tuned.
    /// @param size The view's size, the bar under it included.
    /// @param muted In/out: whether the rig is silent.
    /// @param page The page on show; the bar's button turns back to the gear.
    void draw_tuner_view(const Canvas& canvas, Vec2 size, const Tuner& tuner, bool& muted,
                         Page& page);
} // namespace ui
