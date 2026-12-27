/**************************************************************************/
/* package_list.cpp                                                       */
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
 * @file package_list.cpp
 * @brief Implements the list of baked gear under the shipped one.
 * @author Mustafa Garip
 */

#include "ui/package_list.hpp"

#include <imgui.h>

#include "gear_catalogue.hpp"
#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    namespace
    {
        constexpr float K_ROW = 54.0f;
        constexpr float K_CROSS = 26.0f;

        /// @brief Writes who made a package and what it was made from.
        std::string origin_of(const ShelvedPackage& package)
        {
            const std::optional<std::size_t> gear =
                package.base.empty() ? std::nullopt : find_gear(package.base, std::nullopt);
            const std::string made_from =
                gear.has_value() ? "from " + gear_catalogue()[*gear].name : package.base;
            const std::string made_by = package.author.empty() ? "" : "by " + package.author;
            const bool both = !made_by.empty() && !made_from.empty();
            return made_by + (both ? ", " : "") + made_from;
        }
    } // namespace

    float PackageList::draw(const Canvas& canvas, float width,
                            const std::vector<ShelvedPackage>& packages,
                            const std::vector<std::size_t>& shown, PackageChoice& choice)
    {
        const Palette& colors = palette();
        float y = 0.0f;
        for (const std::size_t index : shown)
        {
            const ShelvedPackage& package = packages[index];
            const Rect box{0.0f, y, width, K_ROW - 6.0f};
            const Rect cross{box.x + box.w - K_CROSS - 6.0f, box.centre().y - 0.5f * K_CROSS,
                             K_CROSS, K_CROSS};
            const bool is_asked = asked_ == package.path;
            ImGui::PushID(package.path.c_str());
            const Press press =
                press_area(canvas, "package", {box.x, box.y, box.w - K_CROSS - 12.0f, box.h});
            tip("Double-click to add");
            canvas.fill(box, press.hovered ? colors.button : colors.well, 5.0f);
            const float room = box.w - K_CROSS - 30.0f;
            canvas.text_within({12.0f, y + 16.0f}, room, package.name,
                               {FontFace::Condensed, 17.0f, colors.ink});
            canvas.text_within({12.0f, y + 35.0f}, room,
                               is_asked ? "Click the cross again to delete the file."
                                        : origin_of(package),
                               {FontFace::Regular, 12.5f, is_asked ? colors.refusal : colors.dim});
            const Press pressed_cross = press_area(canvas, "delete", cross);
            tip("Delete it from your shelf");
            draw_icon(canvas, Icon::Close, cross.centre(),
                      is_asked                ? colors.refusal
                      : pressed_cross.hovered ? colors.ink
                                              : colors.dim);
            ImGui::PopID();
            if (pressed_cross.clicked)
            {
                if (is_asked)
                {
                    choice.removed = package.path;
                }
                asked_ = is_asked ? "" : package.path;
            }
            else if (press.clicked || press.doubled)
            {
                asked_.clear();
            }
            if (press.doubled)
            {
                choice.placed = package.path;
            }
            y += K_ROW;
        }
        return y;
    }
} // namespace ui
