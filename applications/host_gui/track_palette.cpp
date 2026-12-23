/**************************************************************************/
/* track_palette.cpp                                                      */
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
 * @file track_palette.cpp
 * @brief Defines the colours a new track takes and a track's menu offers.
 * @author Mustafa Garip & Sushi Systems
 */

#include "track_palette.hpp"

#include <iterator>

namespace
{
    /// @brief Holds the colours, in the order new tracks take them.
    constexpr ClipLanes::TrackColor K_COLORS[] = {
        0x4E9BE8FFu, 0x59C08AFFu, 0xE8B14EFFu, 0xE0655EFFu,
        0xA77BE8FFu, 0x4EC8C8FFu, 0xE07FB4FFu, 0x9AA7B4FFu,
    };
} // namespace

ClipLanes::TrackColor track_palette_color(std::size_t index) noexcept
{
    return K_COLORS[index % track_palette_size()];
}

std::size_t track_palette_size() noexcept
{
    return std::size(K_COLORS);
}
