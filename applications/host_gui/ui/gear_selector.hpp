/**************************************************************************/
/* gear_selector.hpp                                                      */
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
 * @file gear_selector.hpp
 * @brief Declares the column of tabs and lists gear is chosen in.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <array>
#include <cstddef>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "ui/canvas.hpp"
#include "ui/geometry.hpp"
#include "ui/icons.hpp"

namespace ui
{
    /// @brief Holds one list of a tab: its name and what draws it and carries out its choices.
    struct SelectorList
    {
            const char* name; ///< Names it on the button that turns to it.

            /// @brief Draws the list into a rectangle.
            /// @param search What is typed in the search field; "" for nothing.
            std::function<void(const Canvas& canvas, const Rect& rect, const std::string& search)>
                draw;
    };

    /// @brief Holds one tab and its lists; with more than one, a row of buttons turns to each.
    struct SelectorTab
    {
            Icon icon;                       ///< Holds its icon.
            const char* help;                ///< Holds the line shown on hover.
            std::vector<SelectorList> lists; ///< Holds at least one list.
    };

    /// @brief Draws the column beside the rig: a search field, the tabs, and the list on show. It
    /// knows no kind of thing it lists.
    class GearSelector
    {
        public:
            /// @brief Turns to a tab, given by its place. Every tab opens on its first list when
            /// another was on show.
            void show(std::size_t tab);

            /// @brief Draws the column.
            /// @param tabs The tabs in the order they are drawn; at least one.
            void draw(const Canvas& canvas, Vec2 size, const std::vector<SelectorTab>& tabs);

        private:
            /// @brief Draws the search field.
            void draw_search(const Canvas& canvas, float width);

            /// @brief Draws the tabs, and the buttons of the lists under them.
            /// @return The height below which the list starts.
            float draw_tabs(const Canvas& canvas, float width,
                            const std::vector<SelectorTab>& tabs);

            std::size_t tab_ = 0;

            /// @brief Holds the list on show of each tab that was turned from its first.
            std::map<std::size_t, std::size_t> lists_;
            std::array<char, 64> search_{};
    };
} // namespace ui
