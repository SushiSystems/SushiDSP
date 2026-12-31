/**************************************************************************/
/* cabinet_picture.cpp                                                    */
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
 * @file cabinet_picture.cpp
 * @brief Implements the still picture of a cabinet.
 * @author Mustafa Garip
 */

#include "ui/cabinet_picture.hpp"

#include <algorithm>

#include "cabinet_shape.hpp"
#include "ui/cabinet_finish.hpp"
#include "ui/gear_bodies.hpp"

namespace ui
{
    CabinetPicture picture_of(StockCabinet cabinet)
    {
        return {geometry_of(stock_build(cabinet)),
                skin_of(stock_figures(cabinet).finish, panel_table().front().skin)};
    }

    CabinetPicture picture_of(const SushiDSP::CabinetDesign& design, StockCabinet box,
                              const PanelSkin& amplifier)
    {
        return {geometry_of(design.build.has_value() ? *design.build : stock_build(box)),
                skin_of(design.finish, amplifier)};
    }

    void draw_cabinet(const Canvas& canvas, const Rect& rect, const CabinetPicture& picture,
                      const std::string& name)
    {
        const Vec2 size = cabinet_extent(picture.geometry);
        const float fit = std::min(rect.w / size.x, rect.h / size.y);
        const Vec2 middle = rect.centre();
        const Canvas own =
            canvas.moved({middle.x - 0.5f * fit * size.x, middle.y - 0.5f * fit * size.y})
                .scaled(fit);
        draw_cabinet_body(own, picture.geometry, picture.dress, name);
    }
} // namespace ui
