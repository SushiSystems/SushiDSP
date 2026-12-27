/**************************************************************************/
/* compile_program_fronted_gear.cpp                                       */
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
 * @file compile_program_fronted_gear.cpp
 * @brief Compiles program_fronted_gear.hpp and checks that a host can find it on a node.
 * @author Mustafa Garip
 */

#include <type_traits>

#include <SushiDSP/foundation/core/program_fronted_gear.hpp>

static_assert(std::is_abstract_v<SushiDSP::ProgramFrontedGear>,
              "a product says whose knobs it has");
static_assert(std::is_polymorphic_v<SushiDSP::ProgramFrontedGear>, "a host asks a node for it");
static_assert(std::has_virtual_destructor_v<SushiDSP::ProgramFrontedGear>,
              "a node is deleted through any of its interfaces");
