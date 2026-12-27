/**************************************************************************/
/* in_memory_program_loader.hpp                                           */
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
 * @file in_memory_program_loader.hpp
 * @brief Declares a loader whose modules are names of programs a test added.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <map>
#include <memory>
#include <string>
#include <utility>

#include <SushiDSP/session/gear_package/program_loader.hpp>

#include "support/in_memory_program.hpp"

namespace TestSupport
{
    /// @brief Returns the code of one socket, its module being the bytes a loader knows it by.
    inline SushiDSP::GearProgramFile code_file(const std::string& module)
    {
        return {module, std::make_shared<const std::string>(module)};
    }

    /// @brief Hands out the programs a test added under the bytes of their modules.
    class InMemoryProgramLoader final : public SushiDSP::ProgramLoader
    {
        public:
            /// @brief Adds a program under a module's bytes.
            void add(const std::string& module,
                     std::shared_ptr<const SushiDSP::GearProgram> program)
            {
                programs_[module] = std::move(program);
            }

            std::shared_ptr<const SushiDSP::GearProgram> load(const std::string& module,
                                                              std::string& reason_out) override
            {
                ++loads_;
                const auto found = programs_.find(module);
                if (found == programs_.end())
                {
                    reason_out = "no program of this test.";
                    return nullptr;
                }
                return found->second;
            }

            /// @brief Counts the calls of load().
            std::size_t loads() const noexcept
            {
                return loads_;
            }

        private:
            std::map<std::string, std::shared_ptr<const SushiDSP::GearProgram>> programs_;
            std::size_t loads_ = 0;
    };
} // namespace TestSupport
