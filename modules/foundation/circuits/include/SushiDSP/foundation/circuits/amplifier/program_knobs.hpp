/**************************************************************************/
/* program_knobs.hpp                                                      */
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
 * @file program_knobs.hpp
 * @brief Declares what turns a program's knobs with the knobs of a panel.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <SushiDSP/foundation/circuits/amplifier/panel_stage.hpp>
#include <SushiDSP/foundation/core/gear_program.hpp>
#include <SushiDSP/foundation/core/node_descriptor.hpp>

namespace SushiDSP
{
    /// @brief Names the controls of a panel, in the order PanelValues has them.
    struct PanelControls
    {
            const ParameterDescriptor* first; ///< Holds the first control.
            std::size_t count;                ///< Counts them.
    };

    /// @brief Turns a program's knobs with a panel's. "gain" follows "ch2_gain" while the panel's
    /// "channel" stands on its second step, or else the panel's "gain", over the range the program
    /// names. A knob the panel lacks stays where it starts.
    class ProgramKnobs
    {
        public:
            ProgramKnobs(const std::vector<ProgramKnob>& knobs, const PanelControls& controls);

            /// @brief Returns the channel in use, or 0 where every channel turns the same knobs.
            [[nodiscard]] std::uint32_t channel(const PanelValues& panel) const noexcept;

            /// @brief Hands every knob to a running copy of the program. Audio thread.
            void apply(const PanelValues& panel, RunningProgram& program) const noexcept;

        private:
            /// @brief One knob's control on the panel and the line between their ranges.
            struct Follower
            {
                    std::size_t control;  ///< Holds the control's place on the panel.
                    float control_lowest; ///< Holds the control's left end.
                    float scale;          ///< Holds the knob's travel over the control's.
                    float knob_lowest;    ///< Holds the knob's left end.
            };

            /// @brief Holds one entry a knob; an empty one follows nothing.
            using Followers = std::vector<std::optional<Follower>>;

            /// @brief Finds the knobs' controls whose ids open with a prefix, or without one.
            static Followers followers(const std::vector<ProgramKnob>& knobs,
                                       const PanelControls& controls, const std::string& prefix);

            std::vector<Followers> channels_;
            std::optional<std::size_t> selector_;
    };
} // namespace SushiDSP
