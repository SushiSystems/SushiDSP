/**************************************************************************/
/* blank_panels.hpp                                                       */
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
 * @file blank_panels.hpp
 * @brief Declares the fronts of the gear people write from nothing.
 * @author Mustafa Garip
 */

#pragma once

#include <string>
#include <vector>

#include "ui/panel_library.hpp"

namespace ui
{
    /// @brief Reports whether a product is blank gear, whose knobs belong to a person's code.
    bool is_blank_gear(const std::string& product);

    /// @brief Builds the front of blank gear with a knob for each caption, the first on "knob_1".
    /// @pre is_blank_gear(product), and no more captions than the gear has knobs.
    PanelDescriptor blank_panel(const std::string& product,
                                const std::vector<std::string>& captions);

    /// @brief Builds the fronts with every knob, numbered, for a list that shows the gear empty.
    std::vector<PanelDescriptor> blank_panels();
} // namespace ui
