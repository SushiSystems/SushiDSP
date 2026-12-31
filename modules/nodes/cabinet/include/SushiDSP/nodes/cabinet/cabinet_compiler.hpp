/**************************************************************************/
/* cabinet_compiler.hpp                                                   */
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
 * @file cabinet_compiler.hpp
 * @brief Declares the compiler that turns a built cabinet into an impulse response.
 * @author Mustafa Garip
 */

#pragma once

#include <deque>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include <SushiDSP/nodes/cabinet/cabinet_build.hpp>
#include <SushiDSP/nodes/cabinet/cabinet_render.hpp>
#include <SushiDSP/nodes/cabinet/cabinet_source.hpp>
#include <SushiDSP/nodes/cabinet/computed_microphone.hpp>

namespace SushiDSP
{
    class ConeModel;
    struct CabinetMotion;

    /// @brief Compiles a cabinet's build, heard by one microphone, into the same thing a file
    /// holds: one impulse response. It keeps the last results, so a microphone moves without the
    /// box being solved again. Control thread only.
    /// @see docs/design/SUSHIDSP/COMPUTED_CABINETS.md
    class CabinetCompiler
    {
        public:
            /// @brief Binds the compiler to the rate its responses are played at.
            explicit CabinetCompiler(double sample_rate);
            ~CabinetCompiler();

            CabinetCompiler(const CabinetCompiler&) = delete;
            CabinetCompiler& operator=(const CabinetCompiler&) = delete;
            CabinetCompiler(CabinetCompiler&&) noexcept;
            CabinetCompiler& operator=(CabinetCompiler&&) noexcept;

            /// @brief Compiles one microphone's response.
            /// @param files The sound of each place that plays a file, at the bound rate; null for a
            /// place without one or whose file is missing, which plays its model.
            std::shared_ptr<const CabinetSource> compile(const CabinetBuild& build,
                                                         const ComputedMicrophone& microphone,
                                                         const CabinetSources& files);

        private:
            /// @brief Holds a solved box and what it was solved from.
            struct Solved
            {
                    CabinetBuild build;
                    std::vector<bool> plated; ///< Marks the places a file plays.
                    std::shared_ptr<const CabinetMotion> motion;
            };

            /// @brief Holds a finished response and what it was made from.
            struct Compiled
            {
                    CabinetBuild build;
                    ComputedMicrophone microphone;
                    std::vector<std::string> hashes; ///< Holds the hash of each place's file.
                    std::shared_ptr<const CabinetSource> source;
            };

            /// @brief Returns the cone of a speaker, cut into elements the first time.
            const ConeModel& cone_of(const std::string& model);

            /// @brief Returns how the cabinet moves, solved the first time.
            std::shared_ptr<const CabinetMotion> motion_of(const CabinetBuild& build,
                                                           const std::vector<bool>& plated);

            /// @brief Computes one response.
            CabinetSource make(const CabinetBuild& build, const ComputedMicrophone& microphone,
                               const CabinetSources& files);

            double sample_rate_;
            std::map<std::string, std::unique_ptr<ConeModel>> cones_;
            std::deque<Solved> solved_;
            std::deque<Compiled> compiled_;
    };
} // namespace SushiDSP
