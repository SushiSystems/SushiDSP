/**************************************************************************/
/* compile_slot_settings.cpp                                              */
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
 * @file compile_slot_settings.cpp
 * @brief Compiles slot_settings.hpp and checks that the interface can be implemented and owned.
 * @author Mustafa Garip & Sushi Systems
 */

#include <type_traits>

#include "slot_settings.hpp"

static_assert(std::is_abstract_v<SlotSettings>, "the rig says how a setting is read and written");
static_assert(std::has_virtual_destructor_v<SlotSettings>,
              "an implementation is deleted through its interface");
