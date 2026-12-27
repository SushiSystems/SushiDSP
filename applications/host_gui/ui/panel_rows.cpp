/**************************************************************************/
/* panel_rows.cpp                                                         */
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
 * @file panel_rows.cpp
 * @brief Implements the placing of a row of controls.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/panel_rows.hpp"

#include <algorithm>
#include <cstddef>

namespace ui
{
    void place_row(std::vector<ControlPlacement>& controls, const Row& row,
                   std::initializer_list<RowControl> entries)
    {
        const float steps = static_cast<float>(std::max<std::size_t>(entries.size(), 2) - 1);
        float x = row.from;
        for (const RowControl& entry : entries)
        {
            controls.push_back(
                {entry.param_id, entry.kind, {x, row.y}, entry.size, entry.caption, row.caption_y});
            x += (row.to - row.from) / steps;
        }
    }
} // namespace ui
