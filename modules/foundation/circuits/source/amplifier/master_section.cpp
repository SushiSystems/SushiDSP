/**************************************************************************/
/* master_section.cpp                                                     */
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
 * @file master_section.cpp
 * @brief Implements the presence, the deep control and the master volume.
 * @author Mustafa Garip & Sushi Systems
 */

#include <SushiDSP/foundation/circuits/amplifier/master_section.hpp>

#include <SushiDSP/foundation/core/calibration.hpp>

namespace SushiDSP
{
    namespace
    {
        /// @brief The slope of the presence's shelf.
        constexpr double K_SHELF_Q = 0.707;
    } // namespace

    MasterSection::MasterSection(double sample_rate, const MasterSectionComponents& components)
        : sample_rate_(sample_rate), components_(components)
    {
        if (components.deep)
        {
            deep_shelf_.emplace(sample_rate, components.deep->corner_hz, components.deep->depth_db);
        }
    }

    void MasterSection::apply_knobs(const PanelValues& panel)
    {
        const PresenceControl& presence = components_.presence;
        if (presence_knob_.take(panel[presence.knob]))
        {
            const float gain_db = (panel[presence.knob] - 0.5f) * 2.0f * presence.depth_db;
            presence_shelf_.set_high_shelf(sample_rate_, presence.corner_hz, gain_db, K_SHELF_Q);
        }
        if (deep_shelf_ && deep_knob_.take(panel[components_.deep->knob]))
        {
            deep_shelf_->set_depth(panel[components_.deep->knob]);
        }
        master_gain_ = decibels_to_gain(panel[components_.master]);
    }

    void MasterSection::process(float* samples, std::uint32_t count)
    {
        for (std::uint32_t i = 0; i < count; ++i)
        {
            float sample = presence_shelf_.process_sample(samples[i]);
            if (deep_shelf_)
            {
                sample = deep_shelf_->process_sample(sample);
            }
            samples[i] = sample * master_gain_;
        }
    }

    void MasterSection::reset()
    {
        presence_shelf_.reset();
        if (deep_shelf_)
        {
            deep_shelf_->reset();
        }
    }
} // namespace SushiDSP
