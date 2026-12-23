/**************************************************************************/
/* compile_metered_node.cpp                                               */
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
 * @file compile_metered_node.cpp
 * @brief Checks that a node with a meter is reached and deleted through its interface.
 * @author Mustafa Garip & Sushi Systems
 */

#include <type_traits>

#include <SushiDSP/foundation/core/metered_node.hpp>

static_assert(std::is_abstract_v<SushiDSP::MeteredNode>,
              "every node with a meter says what it played");
static_assert(std::has_virtual_destructor_v<SushiDSP::MeteredNode>,
              "a host deletes a node through its interface");
