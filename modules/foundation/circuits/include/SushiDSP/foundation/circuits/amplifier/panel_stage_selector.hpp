/**************************************************************************/
/* panel_stage_selector.hpp                                               */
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
 * @file panel_stage_selector.hpp
 * @brief Declares the relay that runs one amplifier part of several and mutes while it switches.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/foundation/circuits/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

#include <SushiDSP/foundation/circuits/amplifier/panel_stage.hpp>

namespace SushiDSP
{
    /// @brief Owns the parts one relay chooses between and renders the chosen one. A change of
    /// part or of a switch fades the old one out, moves the switches in silence and fades in.
    /// A relay without parts is a wire.
    class PanelStageSelector
    {
        public:
            /// @param sample_rate The rate process() renders at, in hertz.
            /// @param stages The parts, in the order they are chosen by.
            PanelStageSelector(double sample_rate, std::vector<std::unique_ptr<PanelStage>> stages);

            /// @brief Renders samples through the chosen part. Audio-thread safe.
            /// @param wanted The part's index; past the last one it is the last.
            /// @param input @p samples volts; may be the same buffer as @p output.
            /// @param output @p samples volts.
            void process(std::size_t wanted, const PanelValues& panel, const float* input,
                         float* output, std::uint32_t samples);

            /// @brief Returns every part to rest; the next process() starts without a fade.
            void reset();

            /// @brief Adds the Newton solves of every part since the last call to @p into.
            void take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept;

            /// @brief Reports whether the sounding part and its switches are the ones the panel
            /// asks for, so nothing is fading out.
            [[nodiscard]] bool has_settled(std::size_t wanted, const PanelValues& panel) const;

        private:
            /// @brief Returns the index of the part a request names.
            [[nodiscard]] std::size_t chosen_from(std::size_t wanted) const;

            /// @brief Makes one part the sounding one, at rest, with its switches and knobs moved.
            void activate(std::size_t wanted, const PanelValues& panel);

            /// @brief The parts.
            std::vector<std::unique_ptr<PanelStage>> stages_;

            /// @brief The fade's change per sample.
            float fade_step_;

            /// @brief The sounding part's level in [0, 1].
            float level_ = 1.0f;

            /// @brief The sounding part.
            std::size_t active_ = 0;

            /// @brief The switch positions the sounding part was last given.
            std::uint32_t applied_switches_ = 0;

            /// @brief Whether a part has been activated since the last reset().
            bool started_ = false;
    };
} // namespace SushiDSP
