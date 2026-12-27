/**************************************************************************/
/* gear_program.hpp                                                       */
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
 * @file gear_program.hpp
 * @brief Declares the port to code that a person wrote for a piece of gear.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace SushiDSP
{
    /// @brief Describes a control a program reads.
    struct ProgramKnob
    {
            std::string id;             ///< Names the control; in an amplifier, one of the panel's.
            std::string label;          ///< Holds what stands under the knob.
            std::string unit;           ///< Holds the value's unit, or "".
            float lowest = 0.0f;        ///< Holds the value at the left end.
            float highest = 1.0f;       ///< Holds the value at the right end.
            float default_value = 0.0f; ///< Holds the value at the start.
    };

    /// @brief One running copy of a program, with its own memory. Every call but the destructor
    /// runs on the audio thread and allocates nothing.
    class RunningProgram
    {
        public:
            virtual ~RunningProgram() = default;

            /// @brief Hands a control's value over, in the unit its ProgramKnob names.
            virtual void set_knob(std::size_t index, float value) noexcept = 0;

            /// @brief Renders samples.
            /// @param input @p samples samples; may be the same buffer as @p output.
            /// @pre @p samples is at most what the program was started with.
            /// @return False when the program broke off or ran past its time; it stays stopped and
            /// @p output holds nothing of use.
            [[nodiscard]] virtual bool process(const float* input, float* output,
                                               std::uint32_t samples) noexcept = 0;

            /// @brief Forgets everything heard so far.
            virtual void reset() noexcept = 0;
    };

    /// @brief A program that was checked and is ready to run. Control thread only; shared by every
    /// node that uses it.
    class GearProgram
    {
        public:
            virtual ~GearProgram() = default;

            /// @brief Lists the controls the program reads.
            virtual const std::vector<ProgramKnob>& knobs() const = 0;

            /// @brief Reads how many times the host's rate the program wants to run at where
            /// nothing else sets the rate: 1, 4 or 8. A socket inside a stock circuit has a rate of
            /// its own.
            virtual std::uint32_t oversampling() const = 0;

            /// @brief Starts a copy.
            /// @param sample_rate The rate the copy renders at, in hertz.
            /// @param max_samples The most samples one process() call holds.
            /// @return The copy, or nullptr when the program refused the rate or broke off.
            [[nodiscard]] virtual std::unique_ptr<RunningProgram>
            start(double sample_rate, std::uint32_t max_samples) const = 0;
    };
} // namespace SushiDSP
