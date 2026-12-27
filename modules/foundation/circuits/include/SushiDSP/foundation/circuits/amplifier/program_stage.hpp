/**************************************************************************/
/* program_stage.hpp                                                      */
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
 * @file program_stage.hpp
 * @brief Declares the part of an amplifier that a person's own code is.
 * @author Mustafa Garip
 */

#pragma once

#include <atomic>
#include <cstdint>
#include <memory>

#include <SushiDSP/foundation/circuits/amplifier/panel_stage.hpp>
#include <SushiDSP/foundation/circuits/amplifier/program_knobs.hpp>
#include <SushiDSP/foundation/core/gear_program.hpp>

namespace SushiDSP
{
    /// @brief Says what a program's 1.0 stands for on either side of it, so that one program fits
    /// every amplifier.
    struct ProgramLevels
    {
            float input_units;  ///< What the stage receives for the program's 1.0.
            float output_units; ///< What the stage returns for the program's 1.0.
    };

    /// @brief Runs a program in the place of one of an amplifier's parts, its knobs turned by the
    /// panel's. A program that breaks off or hands out a number that is not finite is silent from
    /// then on.
    /// @see ProgramKnobs for which knob turns which
    class ProgramStage final : public PanelStage
    {
        public:
            /// @brief Starts a copy of a program. Control thread only.
            /// @param stopped Set when the copy breaks off, or here when it does not start.
            ProgramStage(const GearProgram& program, double sample_rate, std::uint32_t max_samples,
                         const PanelControls& controls, const ProgramLevels& levels,
                         std::shared_ptr<std::atomic<bool>> stopped);

            std::uint32_t switch_positions(const PanelValues& panel) const override;
            void apply_switches(const PanelValues& panel) override;
            void apply_knobs(const PanelValues& panel) override;
            void process(const float* input, float* output, std::uint32_t samples) override;
            void reset() override;
            void take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept override;

        private:
            /// @brief The running copy; empty once it broke off.
            std::unique_ptr<RunningProgram> running_;

            /// @brief What turns the program's knobs.
            ProgramKnobs knobs_;

            /// @brief What the program's 1.0 stands for.
            ProgramLevels levels_;

            /// @brief Tells the other threads that the copy broke off.
            std::shared_ptr<std::atomic<bool>> stopped_;

            /// @brief Whether the copy still runs.
            bool runs_ = false;
    };
} // namespace SushiDSP
