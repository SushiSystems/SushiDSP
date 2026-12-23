/**************************************************************************/
/* lane_layout.cpp                                                        */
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
 * @file lane_layout.cpp
 * @brief Implements where the lanes of the tracks page stand.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/lane_layout.hpp"

#include <algorithm>
#include <cmath>

namespace ui
{
    float LaneRow::height() const noexcept
    {
        return clip_height + K_TAKE_HEIGHT * static_cast<float>(takes);
    }

    std::vector<LaneRow> lay_out_lanes(const std::vector<std::uint32_t>& open_takes, float height)
    {
        float left = height;
        for (const std::uint32_t takes : open_takes)
        {
            left -= K_LANE_GAP + K_TAKE_HEIGHT * static_cast<float>(takes);
        }
        const float share = left / static_cast<float>(std::max<std::size_t>(open_takes.size(), 1));
        const float each = std::floor(std::clamp(share, K_LEAST_LANE, K_MOST_LANE));

        std::vector<LaneRow> lanes;
        float top = 0.0f;
        for (const std::uint32_t takes : open_takes)
        {
            lanes.push_back({top, each, takes});
            top += lanes.back().height() + K_LANE_GAP;
        }
        return lanes;
    }

    float height_of(const std::vector<LaneRow>& lanes) noexcept
    {
        return lanes.empty() ? 0.0f : lanes.back().top + lanes.back().height() + K_LANE_GAP;
    }

    std::optional<std::size_t> lane_at(const std::vector<LaneRow>& lanes, float y) noexcept
    {
        for (std::size_t index = 0; index < lanes.size(); ++index)
        {
            if (y >= lanes[index].top && y < lanes[index].top + lanes[index].height())
            {
                return index;
            }
        }
        return std::nullopt;
    }

    std::size_t nearest_lane(const std::vector<LaneRow>& lanes, float y) noexcept
    {
        std::size_t nearest = 0;
        while (nearest + 1 < lanes.size() && y >= lanes[nearest + 1].top)
        {
            ++nearest;
        }
        return nearest;
    }

    std::optional<std::uint32_t> take_at(const LaneRow& lane, float y) noexcept
    {
        const float under = y - lane.top - lane.clip_height;
        if (under < 0.0f || y >= lane.top + lane.height())
        {
            return std::nullopt;
        }
        const auto row = static_cast<std::uint32_t>(under / K_TAKE_HEIGHT);
        return row < lane.takes ? std::optional<std::uint32_t>(lane.takes - 1u - row)
                                : std::nullopt;
    }

    float take_top(const LaneRow& lane, std::uint32_t layer) noexcept
    {
        return lane.top + lane.clip_height +
               K_TAKE_HEIGHT * static_cast<float>(lane.takes - 1u - layer);
    }
} // namespace ui
