/**************************************************************************/
/* chain_view.hpp                                                         */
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
 * @file chain_view.hpp
 * @brief Declares the chain at the bottom of the window: the whole rig as a row of small pictures.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include "chain_edits.hpp"
#include "slot_settings.hpp"
#include "ui/cabinet_picture.hpp"
#include "ui/canvas.hpp"
#include "ui/gear_fronts.hpp"
#include "ui/page.hpp"

namespace ui
{
    /// @brief Draws the chain and the buttons that choose its type. A click selects gear, a drag
    /// moves or replaces it, the right button opens its menu.
    /// @param picture_of Gives each cabinet as it is built and covered.
    /// @param page The page on show; choosing gear, the tuner or the mixer turns it.
    void draw_chain_view(const Canvas& canvas, Vec2 size, SlotSettings& slots, ChainEdits& chain,
                         const FrontOf& front_of, const PictureOf& picture_of, Page& page);
} // namespace ui
