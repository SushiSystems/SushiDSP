/**************************************************************************/
/* program_loader.cpp                                                     */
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
 * @file program_loader.cpp
 * @brief Implements what turns the code in a design into programs that run.
 * @author Mustafa Garip
 */

#include <SushiDSP/session/gear_package/program_loader.hpp>

#include <SushiDSP/foundation/io/sha256.hpp>

namespace SushiDSP
{
    CachingProgramLoader::CachingProgramLoader(ProgramLoader& loader) : loader_(loader)
    {
    }

    std::shared_ptr<const GearProgram> CachingProgramLoader::load(const std::string& module,
                                                                  std::string& reason_out)
    {
        const std::lock_guard<std::mutex> one_at_a_time(loading_);
        std::weak_ptr<const GearProgram>& kept = loaded_[sha256_hex(module.data(), module.size())];
        std::shared_ptr<const GearProgram> program = kept.lock();
        if (program == nullptr)
        {
            program = loader_.load(module, reason_out);
            kept = program;
        }
        return program;
    }

    GearModification modification_of(const GearDesign& design, ProgramLoader& loader,
                                     std::string& reason_out)
    {
        reason_out.clear();
        GearModification modification{design.parts, {}};
        for (const auto& [socket, file] : design.programs)
        {
            std::string refused;
            std::shared_ptr<const GearProgram> program =
                file.module == nullptr ? nullptr : loader.load(*file.module, refused);
            if (program == nullptr)
            {
                reason_out += (reason_out.empty() ? "" : " ") + file.name + " in \"" + socket +
                              "\": " + refused;
                continue;
            }
            modification.programs[socket] = std::move(program);
        }
        return modification;
    }
} // namespace SushiDSP
