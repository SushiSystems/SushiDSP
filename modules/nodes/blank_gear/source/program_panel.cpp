/**************************************************************************/
/* program_panel.cpp                                                      */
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
 * @file program_panel.cpp
 * @brief Implements the controls the programs in blank gear bring with them.
 * @author Mustafa Garip
 */

#include "program_panel.hpp"

#include <algorithm>

namespace SushiDSP::BlankGearParts
{
    ProgramPanel::ProgramPanel(const std::vector<GearSocket>& sockets,
                               const GearModification& modification)
    {
        for (const GearSocket& socket : sockets)
        {
            const auto program = modification.programs.find(socket.id);
            if (program == modification.programs.end() || program->second == nullptr)
            {
                continue;
            }
            for (const ProgramKnob& knob : program->second->knobs())
            {
                const bool known = std::any_of(knobs_.begin(), knobs_.end(),
                                               [&knob](const ProgramKnob& other)
                                               {
                                                   return other.id == knob.id;
                                               });
                if (!known && knobs_.size() < BlankGear::K_KNOB_COUNT)
                {
                    knobs_.push_back(knob);
                }
            }
        }
        for (std::size_t knob = 0; knob < knobs_.size(); ++knob)
        {
            controls_.push_back({knobs_[knob].id.c_str(), knobs_[knob].label.c_str(), 0.0f, 1.0f,
                                 default_position(knob), ParamKind::Linear, ""});
        }
    }

    const std::vector<ProgramKnob>& ProgramPanel::knobs() const noexcept
    {
        return knobs_;
    }

    float ProgramPanel::default_position(std::size_t knob) const
    {
        const ProgramKnob& row = knobs_[knob];
        const float travel = row.highest - row.lowest;
        return travel == 0.0f ? 0.0f : (row.default_value - row.lowest) / travel;
    }

    PanelControls ProgramPanel::controls() const noexcept
    {
        return {controls_.data(), controls_.size()};
    }
} // namespace SushiDSP::BlankGearParts
