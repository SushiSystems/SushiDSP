/**************************************************************************/
/* response_list.hpp                                                      */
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
 * @file response_list.hpp
 * @brief Declares the list of a cabinet's responses, which are edited and put in order there.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <optional>

#include "cabinet_desk.hpp"
#include "ui/canvas.hpp"
#include "ui/geometry.hpp"
#include "ui/response_row.hpp"

namespace ui
{
    /// @brief Holds what happened in the list this frame.
    struct ListEdit
    {
            bool changed = false; ///< Tells that the recipe changed.

            /// @brief Holds the response another file is asked for.
            std::optional<std::size_t> replaced;
    };

    /// @brief Reports whether a cabinet takes another response.
    bool takes_response(const SushiDSP::CabinetDesign& design) noexcept;

    /// @brief Takes a response out of its place and puts it in front of another.
    /// @param gap The place it goes to, counted before it is taken out; the count of the responses
    /// puts it last.
    /// @return True when the order changed.
    bool move_response(SushiDSP::CabinetDesign& design, std::size_t response, std::size_t gap);

    /// @brief Draws a row for each response and carries out what was asked on it. A row is put in
    /// another place by dragging its name, or by its arrows.
    ListEdit draw_response_list(const Canvas& canvas, const Rect& rect, CabinetDesk& desk,
                                SushiDSP::CabinetDesign& design);
} // namespace ui
