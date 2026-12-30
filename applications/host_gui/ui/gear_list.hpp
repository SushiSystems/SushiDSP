/**************************************************************************/
/* gear_list.hpp                                                          */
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
 * @file gear_list.hpp
 * @brief Declares the list of the gear of one kind.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "gear_kind.hpp"
#include "package_shelf.hpp"
#include "ui/canvas.hpp"
#include "ui/gear_filter.hpp"
#include "ui/geometry.hpp"
#include "ui/package_list.hpp"

namespace ui
{
    /// @brief Holds what the list shows.
    struct ListedGear
    {
            GearKind kind;                               ///< Holds the kind of gear.
            Vec2 picture;                                ///< Holds the size of each picture.
            const std::string& search;                   ///< Holds a part of the names, or "".
            std::optional<std::size_t> marked;           ///< Holds the selected gear's index.
            const std::vector<ShelvedPackage>& packages; ///< Holds the baked gear.
    };

    /// @brief Holds what was chosen in the list this frame; at most one is set.
    struct GearChoice
    {
            std::optional<std::size_t> gear; ///< Holds gear to add, as a catalogue index.
            PackageChoice package;           ///< Holds a package to add or to delete.
    };

    /// @brief Lists the shipped gear of a kind under its headings, and what people baked under it.
    /// Gear is dragged to the chain or added with a double click.
    class GearList
    {
        public:
            /// @brief Draws the list into a rectangle, scrolled when it is longer.
            GearChoice draw(const Canvas& canvas, const Rect& rect, const ListedGear& listed);

        private:
            /// @brief Draws a heading that opens and closes its group.
            /// @return True while the group is open.
            bool draw_heading(const Canvas& canvas, const Rect& rect, const std::string& name);

            std::set<std::string> closed_;
            PackageList baked_;
            float height_ = 0.0f;
    };
} // namespace ui
