/**************************************************************************/
/* gear_bench.hpp                                                         */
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
 * @file gear_bench.hpp
 * @brief Declares what any gear with parts and sockets is built on.
 * @author Mustafa Garip
 */

#pragma once

#include <atomic>
#include <cstdint>
#include <memory>
#include <vector>

#include <SushiDSP/foundation/circuits/amplifier/panel_stage.hpp>
#include <SushiDSP/foundation/circuits/amplifier/program_knobs.hpp>
#include <SushiDSP/foundation/circuits/amplifier/program_stage.hpp>
#include <SushiDSP/foundation/core/gear_modification.hpp>
#include <SushiDSP/foundation/core/part_bench.hpp>

namespace SushiDSP
{
    /// @brief Holds what a piece of gear asks for while it is built: its parts, and the program at
    /// each socket. Control thread only.
    class GearBench
    {
        public:
            /// @param modification What differs from the stock gear; it outlives the bench.
            /// @param sample_rate The rate the stages run at, in hertz.
            /// @param max_samples The most samples one process() call of a stage holds.
            /// @param controls The gear's panel.
            GearBench(const GearModification& modification, double sample_rate,
                      std::uint32_t max_samples, const PanelControls& controls);

            /// @brief Reads the rate the stages run at, in hertz.
            [[nodiscard]] double sample_rate() const noexcept;

            /// @brief Hands out the bench the parts pass over.
            [[nodiscard]] PartBench& parts() noexcept;

            /// @brief Notes a socket and returns the program in it, or nullptr.
            /// @param levels What the program's 1.0 stands for at this socket.
            [[nodiscard]] std::unique_ptr<PanelStage> program(const GearSocket& socket,
                                                              const ProgramLevels& levels);

            /// @brief Lists the sockets asked for so far.
            [[nodiscard]] const std::vector<GearSocket>& sockets() const noexcept;

            /// @brief Hands out the flag a program that breaks off sets.
            [[nodiscard]] std::shared_ptr<const std::atomic<bool>> stopped() const noexcept;

        private:
            const GearModification& modification_;
            double sample_rate_;
            std::uint32_t max_samples_;
            PanelControls controls_;
            PartBench parts_;
            std::vector<GearSocket> sockets_;
            std::shared_ptr<std::atomic<bool>> stopped_;
    };
} // namespace SushiDSP
