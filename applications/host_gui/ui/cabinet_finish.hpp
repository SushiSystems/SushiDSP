/**************************************************************************/
/* cabinet_finish.hpp                                                     */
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
 * @file cabinet_finish.hpp
 * @brief Declares how a cabinet can be covered.
 * @author Mustafa Garip
 */

#pragma once

#include <array>
#include <cstddef>
#include <string>

#include "ui/panel_library.hpp"

namespace ui
{
    /// @brief Holds one way to cover a cabinet.
    struct CabinetFinish
    {
            const char* id;   ///< Names it in a recipe.
            const char* name; ///< Names it on screen.
            PanelSkin skin;   ///< Holds its colors.
    };

    /// @brief Counts the finishes.
    inline constexpr std::size_t K_CABINET_FINISH_COUNT = 10;

    /// @brief Lists the finishes in the order they are offered.
    const std::array<CabinetFinish, K_CABINET_FINISH_COUNT>& cabinet_finishes() noexcept;

    /// @brief Returns the colors of a cabinet.
    /// @param finish The finish its recipe names; an empty or unknown one is dressed like the
    /// amplifier.
    /// @param amplifier The colors of the amplifier that feeds it.
    const PanelSkin& skin_of(const std::string& finish, const PanelSkin& amplifier) noexcept;
} // namespace ui
