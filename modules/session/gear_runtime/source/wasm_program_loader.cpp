/**************************************************************************/
/* wasm_program_loader.cpp                                                */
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
 * @file wasm_program_loader.cpp
 * @brief Implements what makes programs of WebAssembly modules.
 * @author Mustafa Garip
 */

#include "wasm_program_loader.hpp"

#include <optional>
#include <system_error>
#include <utility>

#include "program_description.hpp"
#include "program_instance.hpp"
#include "program_module.hpp"
#include "wasm_program.hpp"

namespace SushiDSP
{
    std::shared_ptr<const GearProgram> WasmProgramLoader::load(const std::string& module,
                                                               std::string& reason_out)
    {
        std::shared_ptr<const ProgramEngine> shared = engine();
        if (shared == nullptr)
        {
            reason_out = "the system gave no thread to watch over it.";
            return nullptr;
        }
        const std::shared_ptr<const ProgramModule> compiled =
            ProgramModule::compile(std::move(shared), module, reason_out);
        if (compiled == nullptr)
        {
            return nullptr;
        }
        const std::unique_ptr<ProgramInstance> asked = ProgramInstance::start(compiled, reason_out);
        if (asked == nullptr)
        {
            return nullptr;
        }
        std::optional<ProgramDescription> told = describe_program(*asked, reason_out);
        if (!told.has_value())
        {
            return nullptr;
        }
        return std::make_shared<WasmProgram>(compiled, std::move(*told));
    }

    std::shared_ptr<const ProgramEngine> WasmProgramLoader::engine()
    {
        std::shared_ptr<const ProgramEngine> shared = engine_.lock();
        if (shared == nullptr)
        {
            try
            {
                shared = std::make_shared<const ProgramEngine>();
            }
            catch (const std::system_error&)
            {
                return nullptr;
            }
            engine_ = shared;
        }
        return shared;
    }
} // namespace SushiDSP
