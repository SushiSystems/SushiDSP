/**************************************************************************/
/* package_list.hpp                                                       */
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
 * @file package_list.hpp
 * @brief Declares the list of baked gear under the shipped one.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "package_shelf.hpp"
#include "ui/canvas.hpp"

namespace ui
{
    /// @brief Holds what was chosen in the list this frame, as paths; at most one is set.
    struct PackageChoice
    {
            std::optional<std::string> placed;  ///< Holds a package to put into the chain.
            std::optional<std::string> removed; ///< Holds a package to delete.
    };

    /// @brief Lists baked gear with its name, its maker and what it was made from. A double click
    /// puts one into the chain; the cross deletes it when it is clicked twice.
    class PackageList
    {
        public:
            /// @brief Draws the list from the canvas's origin.
            /// @param shown The packages to list, as places in @p packages.
            /// @return The height it took.
            float draw(const Canvas& canvas, float width,
                       const std::vector<ShelvedPackage>& packages,
                       const std::vector<std::size_t>& shown, PackageChoice& choice);

        private:
            /// @brief Holds the package whose cross was clicked once.
            std::string asked_;
    };
} // namespace ui
