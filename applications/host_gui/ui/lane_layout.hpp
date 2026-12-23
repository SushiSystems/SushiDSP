/**************************************************************************/
/* lane_layout.hpp                                                        */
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
 * @file lane_layout.hpp
 * @brief Declares where the lanes of the tracks page stand.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace ui
{
    /// @brief Holds where one lane stands, in design units under the first lane's top.
    struct LaneRow
    {
            float top = 0.0f;         ///< Holds its top.
            float clip_height = 0.0f; ///< Holds the height of what it plays.
            std::uint32_t takes = 0;  ///< Counts the rows of takes open under that.

            /// @brief Returns the height of the lane with its takes.
            float height() const noexcept;
    };

    /// @brief Holds the height of a row of takes.
    inline constexpr float K_TAKE_HEIGHT = 34.0f;

    /// @brief Holds the lowest and the highest a lane is drawn.
    inline constexpr float K_LEAST_LANE = 70.0f;
    inline constexpr float K_MOST_LANE = 128.0f;

    /// @brief Holds the gap under a lane.
    inline constexpr float K_LANE_GAP = 2.0f;

    /// @brief Divides a height among the lanes; past its limits a lane leaves some of it free or
    /// goes over it.
    /// @param open_takes How many rows of takes each lane shows.
    std::vector<LaneRow> lay_out_lanes(const std::vector<std::uint32_t>& open_takes, float height);

    /// @brief Returns the height all the lanes take.
    float height_of(const std::vector<LaneRow>& lanes) noexcept;

    /// @brief Finds the lane a height falls on, its takes included.
    std::optional<std::size_t> lane_at(const std::vector<LaneRow>& lanes, float y) noexcept;

    /// @brief Finds the lane nearest to a height.
    /// @pre lanes is not empty.
    std::size_t nearest_lane(const std::vector<LaneRow>& lanes, float y) noexcept;

    /// @brief Finds the row of takes of a lane a height falls on, the first recorded being 0. The
    /// last recorded is drawn first.
    std::optional<std::uint32_t> take_at(const LaneRow& lane, float y) noexcept;

    /// @brief Returns the top of a row of takes.
    /// @pre layer is below lane.takes.
    float take_top(const LaneRow& lane, std::uint32_t layer) noexcept;
} // namespace ui
