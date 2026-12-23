/**************************************************************************/
/* mixer_desk.hpp                                                         */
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
 * @file mixer_desk.hpp
 * @brief Declares the interface of the mixer: which strips there are, and what they play.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <vector>

#include "ui/geometry.hpp"
#include "ui/mixer_model.hpp"

/// @brief Reads which strips the rig on show has, switches them off and on and changes the
/// microphones among them. GUI thread only.
class MixerDesk
{
    public:
        virtual ~MixerDesk() = default;

        /// @brief Lists the strips in their groups; empty for a chain without an amplifier.
        virtual std::vector<ui::MixerGroup> strips() const = 0;

        /// @brief Reports whether a strip's or a group's slot is switched off.
        virtual bool is_switched_off(ui::SlotId slot) const = 0;

        /// @brief Switches a strip or a group off or on, by its slot. What is off is not computed,
        /// nor is anything only it feeds or only it hears.
        virtual void set_switched_off(ui::SlotId slot, bool switched_off) = 0;

        /// @brief Reads the largest sample a strip played since the last call, and starts over.
        virtual float take_strip_peak(ui::SlotId strip) = 0;

        /// @brief Removes a microphone.
        virtual void remove_microphone(ui::SlotId microphone) = 0;

        /// @brief Rewires the rig after a microphone moved to or from its room's far strip.
        virtual void rewire() = 0;
};
