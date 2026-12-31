/**************************************************************************/
/* response_row.hpp                                                       */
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
 * @file response_row.hpp
 * @brief Declares the controls of one response of a cabinet and of the whole.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <cstdint>

#include <SushiDSP/nodes/cabinet/cabinet_design.hpp>

#include "ui/canvas.hpp"

namespace ui
{
    /// @brief Holds the height of a response's row, in design units.
    inline constexpr float K_RESPONSE_ROW_HEIGHT = 50.0f;

    /// @brief Names the payload of a dragged response, which holds its place as a std::size_t.
    inline constexpr const char* K_RESPONSE_PAYLOAD = "SUSHIDSP_RESPONSE";

    /// @brief Holds the height of the row of the whole cabinet.
    inline constexpr float K_WHOLE_ROW_HEIGHT = 60.0f;

    /// @brief Names what a person asked of a response beside turning its knobs.
    enum class ResponseAction : std::uint8_t
    {
        None,
        MoveUp,
        MoveDown,
        Copy,
        Replace,
        Remove
    };

    /// @brief Holds what happened on a response's row this frame.
    struct RowEdit
    {
            bool changed = false;                         ///< Tells that a setting changed.
            ResponseAction action = ResponseAction::None; ///< Holds what was asked for.
    };

    /// @brief Draws the names of the knobs over the rows.
    void draw_response_heads(const Canvas& canvas, float width);

    /// @brief Draws a response's row and changes its settings. Its name can be dragged.
    /// @param index The response's place, which gives its number and its color.
    /// @param missing True when its file is not there.
    /// @param speakers How many speakers the computed cabinet has; 0 without one.
    RowEdit draw_response_row(const Canvas& canvas, float width, std::size_t index, bool missing,
                              std::size_t speakers, SushiDSP::CabinetResponse& response);

    /// @brief Draws the cuts and the level of the whole cabinet.
    /// @return True on the frames one of them changed.
    bool draw_whole_row(const Canvas& canvas, float width, SushiDSP::CabinetDesign& design);
} // namespace ui
