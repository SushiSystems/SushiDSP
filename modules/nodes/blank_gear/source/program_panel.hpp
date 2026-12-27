/**************************************************************************/
/* program_panel.hpp                                                      */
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
 * @file program_panel.hpp
 * @brief Declares the controls the programs in blank gear bring with them.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <vector>

#include <SushiDSP/foundation/circuits/amplifier/program_knobs.hpp>
#include <SushiDSP/foundation/core/gear_modification.hpp>
#include <SushiDSP/foundation/core/node_descriptor.hpp>
#include <SushiDSP/nodes/blank_gear/blank_gear.hpp>

namespace SushiDSP::BlankGearParts
{
    /// @brief Lays the knobs of every program onto the numbered knobs of a blank panel. A knob two
    /// programs name alike is one knob; those past the panel's last stay at their defaults.
    class ProgramPanel
    {
        public:
            /// @brief Holds no knob.
            ProgramPanel() = default;

            /// @param sockets The gear's sockets, in the order the signal meets them.
            ProgramPanel(const std::vector<GearSocket>& sockets,
                         const GearModification& modification);

            /// @brief Lists the knobs, the first on the panel's first.
            [[nodiscard]] const std::vector<ProgramKnob>& knobs() const noexcept;

            /// @brief Returns where a knob stands at the start, in [0, 1].
            [[nodiscard]] float default_position(std::size_t knob) const;

            /// @brief Names the knobs for a bench, each from 0 to 1. Valid as long as this panel.
            [[nodiscard]] PanelControls controls() const noexcept;

        private:
            std::vector<ProgramKnob> knobs_;
            std::vector<ParameterDescriptor> controls_;
    };
} // namespace SushiDSP::BlankGearParts
