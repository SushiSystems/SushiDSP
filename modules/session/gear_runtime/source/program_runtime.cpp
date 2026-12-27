/**************************************************************************/
/* program_runtime.cpp                                                    */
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
 * @file program_runtime.cpp
 * @brief Implements the loader every rig of the process shares.
 * @author Mustafa Garip
 */

#include <SushiDSP/session/gear_runtime/program_runtime.hpp>

#include "wasm_program_loader.hpp"

namespace SushiDSP
{
    ProgramLoader& program_runtime()
    {
        static WasmProgramLoader programs;
        static CachingProgramLoader loader(programs);
        return loader;
    }
} // namespace SushiDSP
