/**************************************************************************/
/* program_knobs.cpp                                                      */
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
 * @file program_knobs.cpp
 * @brief Implements ProgramKnobs.
 * @author Mustafa Garip
 */

#include <SushiDSP/foundation/circuits/amplifier/program_knobs.hpp>

#include <algorithm>

namespace SushiDSP
{
    namespace
    {
        /// @brief Returns the place of a control on a panel.
        std::optional<std::size_t> place_of(const std::string& id, const PanelControls& controls)
        {
            const ParameterDescriptor* const last = controls.first + controls.count;
            const ParameterDescriptor* const found =
                std::find_if(controls.first, last,
                             [&id](const ParameterDescriptor& control)
                             {
                                 return id == control.id;
                             });
            return found == last ? std::nullopt
                                 : std::optional<std::size_t>(found - controls.first);
        }
    } // namespace

    ProgramKnobs::ProgramKnobs(const std::vector<ProgramKnob>& knobs, const PanelControls& controls)
    {
        const std::optional<std::size_t> selector = place_of("channel", controls);
        const float channels = selector.has_value() ? controls.first[*selector].max : 0.0f;
        for (int channel = 0; channel <= static_cast<int>(channels); ++channel)
        {
            const std::string prefix = "ch" + std::to_string(channel + 1) + "_";
            channels_.push_back(followers(knobs, controls, prefix));
        }

        const auto same_control =
            [](const std::optional<Follower>& one, const std::optional<Follower>& other)
        {
            return one.has_value() == other.has_value() &&
                   (!one.has_value() || one->control == other->control);
        };
        const bool differ =
            std::any_of(channels_.begin(), channels_.end(),
                        [this, &same_control](const Followers& channel)
                        {
                            return !std::equal(channel.begin(), channel.end(),
                                               channels_.front().begin(), same_control);
                        });
        if (differ)
        {
            selector_ = selector;
        }
    }

    ProgramKnobs::Followers ProgramKnobs::followers(const std::vector<ProgramKnob>& knobs,
                                                    const PanelControls& controls,
                                                    const std::string& prefix)
    {
        Followers found;
        for (const ProgramKnob& knob : knobs)
        {
            std::optional<std::size_t> place = place_of(prefix + knob.id, controls);
            if (!place.has_value())
            {
                place = place_of(knob.id, controls);
            }
            if (!place.has_value())
            {
                found.push_back(std::nullopt);
                continue;
            }
            const ParameterDescriptor& control = controls.first[*place];
            const float travel = control.max - control.min;
            const float scale = travel == 0.0f ? 0.0f : (knob.highest - knob.lowest) / travel;
            found.push_back(Follower{*place, control.min, scale, knob.lowest});
        }
        return found;
    }

    std::uint32_t ProgramKnobs::channel(const PanelValues& panel) const noexcept
    {
        const auto last = static_cast<std::uint32_t>(channels_.size() - 1);
        return selector_.has_value() ? std::min(panel.choice(*selector_), last) : 0u;
    }

    void ProgramKnobs::apply(const PanelValues& panel, RunningProgram& program) const noexcept
    {
        const Followers& in_use = channels_[channel(panel)];
        for (std::size_t knob = 0; knob < in_use.size(); ++knob)
        {
            if (in_use[knob].has_value())
            {
                const Follower& follower = *in_use[knob];
                const float turned = panel[follower.control] - follower.control_lowest;
                program.set_knob(knob, follower.knob_lowest + turned * follower.scale);
            }
        }
    }
} // namespace SushiDSP
