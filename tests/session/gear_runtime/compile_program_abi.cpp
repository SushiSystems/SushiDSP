/**************************************************************************/
/* compile_program_abi.cpp                                                */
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
 * @file compile_program_abi.cpp
 * @brief Compiles program_abi.hpp on its own and pins what modules that exist rely on.
 * @author Mustafa Garip
 */

#include <SushiDSP/session/gear_runtime/program_abi.hpp>

namespace Abi = SushiDSP::ProgramAbi;

static_assert(static_cast<int>(Abi::KnobText::Id) == 0, "a baked module asks by number");
static_assert(static_cast<int>(Abi::KnobText::Label) == 1, "a baked module asks by number");
static_assert(static_cast<int>(Abi::KnobText::Unit) == 2, "a baked module asks by number");
static_assert(static_cast<int>(Abi::KnobValue::Lowest) == 0, "a baked module asks by number");
static_assert(static_cast<int>(Abi::KnobValue::Highest) == 1, "a baked module asks by number");
static_assert(static_cast<int>(Abi::KnobValue::Start) == 2, "a baked module asks by number");
static_assert(Abi::K_BLOCK_SAMPLES * sizeof(float) < Abi::K_MOST_MEMORY_BYTES,
              "a program's block fits its memory");
