/**************************************************************************/
/* program_slot.hpp                                                       */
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
 * @file program_slot.hpp
 * @brief Declares a place in a piece of gear that a program can stand in.
 * @author Mustafa Garip
 */

#pragma once

#include <cstdint>
#include <memory>
#include <utility>

#include <SushiDSP/foundation/circuits/amplifier/panel_stage.hpp>

namespace SushiDSP
{
    /// @brief Holds a person's program, or nothing.
    class ProgramSlot
    {
        public:
            /// @brief Holds nothing.
            ProgramSlot() = default;

            /// @param program The program, or nullptr.
            explicit ProgramSlot(std::unique_ptr<PanelStage> program) : program_(std::move(program))
            {
            }

            /// @brief Reports whether a program stands here.
            [[nodiscard]] bool is_filled() const noexcept
            {
                return program_ != nullptr;
            }

            /// @brief Runs the program, where there is one. Audio thread.
            /// @param input @p samples samples; may be the same buffer as @p output.
            /// @param output Takes the program's samples.
            /// @return Where the signal is now: @p output, or @p input where no program stands.
            const float* run(const PanelValues& panel, const float* input, float* output,
                             std::uint32_t samples)
            {
                if (program_ == nullptr)
                {
                    return input;
                }
                program_->apply_knobs(panel);
                program_->process(input, output, samples);
                return output;
            }

            /// @brief Returns the program to rest.
            void reset()
            {
                if (program_ != nullptr)
                {
                    program_->reset();
                }
            }

        private:
            /// @brief The program.
            std::unique_ptr<PanelStage> program_;
    };
} // namespace SushiDSP
