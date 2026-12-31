/**************************************************************************/
/* cabinet_picture.hpp                                                    */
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
 * @file cabinet_picture.hpp
 * @brief Declares the still picture of a cabinet, seen a little from the side.
 * @author Mustafa Garip
 */

#pragma once

#include <functional>
#include <string>

#include <SushiDSP/nodes/cabinet/cabinet_design.hpp>
#include <SushiDSP/nodes/room/cabinet_geometry.hpp>

#include "stock_cabinets.hpp"
#include "ui/canvas.hpp"
#include "ui/geometry.hpp"
#include "ui/panel_library.hpp"

namespace ui
{
    /// @brief Holds what a picture shows of a cabinet.
    struct CabinetPicture
    {
            SushiDSP::room::CabinetGeometry geometry; ///< Holds its box and its speakers.
            PanelSkin dress;                          ///< Holds its colors.
    };

    /// @brief Returns the picture of the cabinet in a slot.
    /// @param box The ready-made cabinet nearest to its box.
    using PictureOf = std::function<CabinetPicture(SlotId slot, StockCabinet box)>;

    /// @brief Returns the picture of a ready-made cabinet.
    CabinetPicture picture_of(StockCabinet cabinet);

    /// @brief Returns the picture of the cabinet of a recipe.
    /// @param box The box a cabinet of recordings alone has in its room.
    /// @param amplifier The colors of the amplifier that feeds it.
    CabinetPicture picture_of(const SushiDSP::CabinetDesign& design, StockCabinet box,
                              const PanelSkin& amplifier);

    /// @brief Draws a cabinet from the front into a rectangle, as large as fits and centred.
    /// @param name The word on its badge.
    void draw_cabinet(const Canvas& canvas, const Rect& rect, const CabinetPicture& picture,
                      const std::string& name);
} // namespace ui
