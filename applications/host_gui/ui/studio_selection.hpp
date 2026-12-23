/**************************************************************************/
/* studio_selection.hpp                                                   */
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
 * @file studio_selection.hpp
 * @brief Declares what is chosen in the studio.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <optional>

#include "ui/scene_interaction.hpp"

namespace ui
{
    /// @brief Holds the room and the item someone works on.
    struct StudioSelection
    {
            std::size_t room = 0;            ///< Holds the room worked on.
            std::optional<std::size_t> only; ///< Holds the one room on show, or nullopt for all.
            std::optional<SceneItem> item;   ///< Holds the selected item in that room.
    };
} // namespace ui
