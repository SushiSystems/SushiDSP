/**************************************************************************/
/* compile_amplifier_panels.cpp                                           */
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
 * @file compile_amplifier_panels.cpp
 * @brief Compiles amplifier_panels.hpp, whose panels test_panel_library.cpp checks.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/amplifier_panels.hpp"

#include <type_traits>

static_assert(std::is_same_v<decltype(ui::amplifier_panels()), std::vector<ui::PanelDescriptor>>,
              "the library owns a front for every amplifier");
