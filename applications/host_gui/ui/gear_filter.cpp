/**************************************************************************/
/* gear_filter.cpp                                                        */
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
 * @file gear_filter.cpp
 * @brief Implements the gear selector's filter.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/gear_filter.hpp"

#include <algorithm>
#include <cctype>

namespace ui
{
    namespace
    {
        /// @brief Returns a copy of a text in lower case.
        std::string to_lower(const std::string& text)
        {
            std::string folded = text;
            std::transform(folded.begin(), folded.end(), folded.begin(),
                           [](unsigned char letter)
                           {
                               return static_cast<char>(std::tolower(letter));
                           });
            return folded;
        }
    } // namespace

    GearTab tab_of(GearKind kind) noexcept
    {
        switch (kind)
        {
        case GearKind::Amplifier:
            return GearTab::Amplifiers;
        case GearKind::Cabinet:
            return GearTab::Cabinets;
        case GearKind::Rack:
            return GearTab::Racks;
        case GearKind::Pedal:
        case GearKind::Hidden:
            break;
        }
        return GearTab::Pedals;
    }

    std::vector<GearGroup> filter_gear(const std::vector<GearItem>& items, GearTab tab,
                                       const std::string& search)
    {
        const std::string needle = to_lower(search);
        std::vector<GearGroup> groups;
        for (std::size_t index = 0; index < items.size(); ++index)
        {
            const GearItem& item = items[index];
            if (tab_of(item.kind) != tab || to_lower(item.name).find(needle) == std::string::npos)
            {
                continue;
            }
            auto group = std::find_if(groups.begin(), groups.end(),
                                      [&item](const GearGroup& candidate)
                                      {
                                          return candidate.name == item.group;
                                      });
            if (group == groups.end())
            {
                groups.push_back(GearGroup{item.group, {}});
                group = groups.end() - 1;
            }
            group->items.push_back(index);
        }
        return groups;
    }
} // namespace ui
