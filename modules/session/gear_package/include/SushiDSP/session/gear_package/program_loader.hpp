/**************************************************************************/
/* program_loader.hpp                                                     */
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
 * @file program_loader.hpp
 * @brief Declares what turns the code in a design into programs that run.
 * @author Mustafa Garip
 */

#pragma once

#include <map>
#include <memory>
#include <mutex>
#include <string>

#include <SushiDSP/foundation/core/gear_modification.hpp>
#include <SushiDSP/session/gear_package/gear_design.hpp>

namespace SushiDSP
{
    /// @brief Checks a compiled module and makes it ready to run. The module may be anybody's, so a
    /// loader's programs reach nothing outside their own memory. Control thread only.
    class ProgramLoader
    {
        public:
            virtual ~ProgramLoader() = default;

            /// @brief Loads a module.
            /// @param reason_out Receives why it was refused.
            /// @return The program, or nullptr.
            [[nodiscard]] virtual std::shared_ptr<const GearProgram>
            load(const std::string& module, std::string& reason_out) = 0;
    };

    /// @brief Keeps every program another loader made for as long as something plays it, so a rig
    /// that is rebuilt does not compile its code again. Any control thread; one load at a time.
    class CachingProgramLoader final : public ProgramLoader
    {
        public:
            /// @param loader Makes the programs; it outlives this one.
            explicit CachingProgramLoader(ProgramLoader& loader);

            std::shared_ptr<const GearProgram> load(const std::string& module,
                                                    std::string& reason_out) override;

        private:
            ProgramLoader& loader_;
            std::mutex loading_;

            /// @brief The programs by the hash of their modules.
            std::map<std::string, std::weak_ptr<const GearProgram>> loaded_;
    };

    /// @brief Returns what a node takes for a design: its parts, and its programs loaded.
    /// @param reason_out Receives which socket's program was refused and why; its socket is left
    /// stock. "" when every program was loaded.
    [[nodiscard]] GearModification modification_of(const GearDesign& design, ProgramLoader& loader,
                                                   std::string& reason_out);
} // namespace SushiDSP
