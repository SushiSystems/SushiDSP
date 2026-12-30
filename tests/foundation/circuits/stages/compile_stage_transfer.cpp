/**************************************************************************/
/* compile_stage_transfer.cpp                                             */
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
 * @file compile_stage_transfer.cpp
 * @brief Checks at compile time that a stage's transfer is an interface over plain points.
 * @author Mustafa Garip
 */

#include <type_traits>

#include <SushiDSP/foundation/circuits/stages/stage_transfer.hpp>

static_assert(std::is_trivially_copyable_v<SushiDSP::StagePoint>, "a point is returned by value");
static_assert(std::is_abstract_v<SushiDSP::StageTransfer>, "a stage describes its own transfer");
static_assert(std::has_virtual_destructor_v<SushiDSP::StageTransfer> ||
                  !std::is_destructible_v<SushiDSP::StageTransfer>,
              "no caller deletes a transfer through its interface unless the destructor is virtual");
