/**************************************************************************/
/* panel_stage.hpp                                                        */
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
 * @file panel_stage.hpp
 * @brief Declares the interface of an amplifier part that reads the panel and renders samples.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/foundation/circuits/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>

#include <SushiDSP/foundation/math/newton_raphson_solver.hpp>

namespace SushiDSP
{
    /// @brief The panel's smoothed values, addressed by the amplifier's own parameter indices.
    class PanelValues
    {
        public:
            /// @param values The first of the values; not owned, and valid for one control period.
            explicit PanelValues(const float* values) : values_(values)
            {
            }

            /// @brief Returns one control's value in its descriptor's units.
            [[nodiscard]] float operator[](std::size_t index) const
            {
                return values_[index];
            }

            /// @brief Reports whether a two-position switch is on.
            [[nodiscard]] bool is_on(std::size_t index) const
            {
                return values_[index] >= 0.5f;
            }

            /// @brief Returns the step a Choice stands on.
            [[nodiscard]] std::uint32_t choice(std::size_t index) const
            {
                return static_cast<std::uint32_t>(values_[index] + 0.5f);
            }

        private:
            /// @brief The first of the values.
            const float* values_;
    };

    /// @brief One part of an amplifier: a channel up to the loop's send, or what follows its
    /// return. Every call after construction runs on the audio thread and allocates nothing.
    class PanelStage
    {
        public:
            virtual ~PanelStage() = default;

            /// @brief Returns a number that differs whenever a switch this part reads has moved.
            [[nodiscard]] virtual std::uint32_t
            switch_positions(const PanelValues& panel) const = 0;

            /// @brief Moves the switches; the caller has muted the part.
            virtual void apply_switches(const PanelValues& panel) = 0;

            /// @brief Moves the knobs, while the part is sounding.
            virtual void apply_knobs(const PanelValues& panel) = 0;

            /// @brief Renders samples.
            /// @param input @p samples volts; may be the same buffer as @p output.
            /// @param output @p samples volts.
            virtual void process(const float* input, float* output, std::uint32_t samples) = 0;

            /// @brief Returns every tube and capacitor to rest.
            virtual void reset() = 0;

            /// @brief Adds the Newton solves run since the last call to @p into.
            virtual void take_newton_tally(NewtonRaphsonSolver::Tally& into) noexcept = 0;
    };
} // namespace SushiDSP
