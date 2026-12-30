/**************************************************************************/
/* master_section.hpp                                                     */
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
 * @file master_section.hpp
 * @brief Declares the presence, the deep control and the master volume behind a power amplifier.
 * @author Mustafa Garip & Sushi Systems
 * @see modules/foundation/circuits/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>

#include <SushiDSP/foundation/circuits/amplifier/host_rate_stage.hpp>
#include <SushiDSP/foundation/circuits/knob_tracker.hpp>
#include <SushiDSP/foundation/circuits/stages/resonance_control.hpp>
#include <SushiDSP/foundation/math/biquad.hpp>

namespace SushiDSP
{
    /// @brief A presence control: a high shelf that is flat with the knob in the middle.
    struct PresenceControl
    {
            std::size_t knob; ///< The knob's index on the panel.
            float corner_hz;  ///< Where the shelf turns.
            float depth_db;   ///< The lift at the knob's top and the cut at its bottom.
    };

    /// @brief A deep control: a low shelf that is flat with the knob at its bottom.
    struct DeepControl
    {
            std::size_t knob; ///< The knob's index on the panel.
            float corner_hz;  ///< Where the shelf turns.
            float depth_db;   ///< The lift at the knob's top.
    };

    /// @brief What an amplifier has behind its power stage.
    struct MasterSectionComponents
    {
            std::size_t master;              ///< The master volume's index on the panel.
            PresenceControl presence;        ///< The presence.
            std::optional<DeepControl> deep; ///< The deep control, where there is one.
    };

    /// @brief The master section of an amplifier whose power stage is modelled without its
    /// feedback: the two feedback controls as shelves, then the master volume in decibels.
    class MasterSection final : public HostRateStage
    {
        public:
            /// @param sample_rate The host's rate, in hertz.
            MasterSection(double sample_rate, const MasterSectionComponents& components);

            void apply_knobs(const PanelValues& panel) override;
            void process(float* samples, std::uint32_t count) override;
            void reset() override;

        private:
            /// @brief The host's rate, in hertz.
            double sample_rate_;

            /// @brief The controls and their shelves.
            MasterSectionComponents components_;

            /// @brief The presence's shelf.
            Biquad presence_shelf_;

            /// @brief The deep control's shelf, where there is one.
            std::optional<ResonanceControl> deep_shelf_;

            /// @brief The positions the shelves stand at.
            KnobTracker presence_knob_, deep_knob_;

            /// @brief What the master volume passes.
            float master_gain_ = 0.0f;
    };
} // namespace SushiDSP
