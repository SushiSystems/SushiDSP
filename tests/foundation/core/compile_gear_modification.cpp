/**************************************************************************/
/* compile_gear_modification.cpp                                          */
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
 * @file compile_gear_modification.cpp
 * @brief Compiles gear_modification.hpp and checks that a change is plain data.
 * @author Mustafa Garip
 */

#include <type_traits>

#include <SushiDSP/foundation/core/gear_modification.hpp>

static_assert(std::is_aggregate_v<SushiDSP::Part>, "a part is a row a bench writes");
static_assert(std::is_aggregate_v<SushiDSP::GearSocket>, "a socket is a row a bench writes");
static_assert(std::is_copy_constructible_v<SushiDSP::GearModification>,
              "a host keeps a copy of what it hands to a node");
