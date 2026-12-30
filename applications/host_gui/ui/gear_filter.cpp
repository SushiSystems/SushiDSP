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

        /// @brief Returns the kind of what a package was made from.
        GearKind kind_of(const ShelvedPackage& package)
        {
            return package.base.empty() ? GearKind::Cabinet : gear_kind_of(package.base);
        }
    } // namespace

    std::vector<GearGroup> filter_gear(const std::vector<GearItem>& items, GearKind kind,
                                       const std::string& search)
    {
        const std::string needle = to_lower(search);
        std::vector<GearGroup> groups;
        for (std::size_t index = 0; index < items.size(); ++index)
        {
            const GearItem& item = items[index];
            if (!item.is_offered || item.kind != kind ||
                to_lower(item.name).find(needle) == std::string::npos)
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

    std::vector<std::size_t> filter_packages(const std::vector<ShelvedPackage>& packages,
                                             GearKind kind, const std::string& search)
    {
        const std::string needle = to_lower(search);
        std::vector<std::size_t> shown;
        for (std::size_t index = 0; index < packages.size(); ++index)
        {
            if (kind_of(packages[index]) == kind &&
                to_lower(packages[index].name).find(needle) != std::string::npos)
            {
                shown.push_back(index);
            }
        }
        return shown;
    }
} // namespace ui
