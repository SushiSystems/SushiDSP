/**************************************************************************/
/* selected_cabinet.hpp                                                   */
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
 * @file selected_cabinet.hpp
 * @brief Declares the question whether the selected slot is a cabinet, and which.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <optional>

#include "chain_edits.hpp"
#include "ui/geometry.hpp"

namespace ui
{
    /// @brief Holds the cabinet that is selected in the chain.
    struct SelectedCabinet
    {
            SlotId slot = 0;      ///< Holds its slot.
            std::size_t lane = 0; ///< Holds the lane it stands in.
    };

    /// @brief Returns the selected cabinet, or nothing when anything else or nothing is selected.
    std::optional<SelectedCabinet> selected_cabinet(const ChainEdits& chain);
} // namespace ui
