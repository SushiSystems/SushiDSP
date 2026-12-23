/**************************************************************************/
/* musical_grid.hpp                                                       */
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
 * @file musical_grid.hpp
 * @brief Declares the grid the tracks page draws and rounds to.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include <SushiDSP/nodes/capture/musical_clock.hpp>

#include "ui/timeline_scale.hpp"

namespace ui
{
    /// @brief Names how a grid divides a beat.
    enum class GridFeel : std::uint8_t
    {
        Straight, ///< In halves and quarters.
        Triplet   ///< In thirds and sixths.
    };

    /// @brief Holds how far apart the lines of a grid stand.
    struct GridStep
    {
            std::uint32_t bars = 1;  ///< Holds the bars from line to line; 0 for parts of a beat.
            std::uint32_t parts = 1; ///< Holds how many parts a beat has, when bars is 0.
    };

    /// @brief Names what a line of the grid opens.
    enum class GridMark : std::uint8_t
    {
        Bar, ///< A bar.
        Beat, ///< A beat inside a bar.
        Part ///< A part of a beat.
    };

    /// @brief Holds one line of a grid.
    struct GridLine
    {
            std::uint64_t frame = 0;       ///< Holds the timeline frame it stands on.
            float x = 0.0f;                ///< Holds where it is drawn.
            std::uint64_t bar = 1;         ///< Holds the bar it lies in, counted from 1.
            GridMark mark = GridMark::Bar; ///< Holds what it opens.
    };

    /// @brief Holds how near two lines of a grid come before it takes a wider step, in units.
    inline constexpr float K_LEAST_GRID_SPACING = 11.0f;

    /// @brief Returns the finest step whose lines stand K_LEAST_GRID_SPACING apart: from
    /// sixteenth notes, or triplets of them, up to 64 bars.
    GridStep grid_step(const TimelineScale& scale, const SushiDSP::MusicalClock& clock,
                       GridFeel feel);

    /// @brief Rounds a frame to the nearest line of a grid, the earlier of two as near.
    std::uint64_t snapped(std::uint64_t frame, const GridStep& step,
                          const SushiDSP::MusicalClock& clock);

    /// @brief Lists the lines a view of a width shows, left to right.
    std::vector<GridLine> grid_lines(const TimelineScale& scale,
                                     const SushiDSP::MusicalClock& clock, const GridStep& step,
                                     float width);
} // namespace ui
