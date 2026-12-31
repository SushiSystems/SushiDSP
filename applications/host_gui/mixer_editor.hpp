/**************************************************************************/
/* mixer_editor.hpp                                                       */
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
 * @file mixer_editor.hpp
 * @brief Declares the strips of the rig that is open and the edits of them.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include "mixer_desk.hpp"
#include "open_rig.hpp"

/// @brief Reads the strips of the rig that is open, switches them and changes the microphones
/// among them. GUI thread only.
class MixerEditor final : public MixerDesk
{
    public:
        using SlotId = OpenRig::SlotId;

        /// @brief Binds the editor to a rig, which outlives it.
        explicit MixerEditor(OpenRig& rig);

        MixerEditor(const MixerEditor&) = delete;
        MixerEditor& operator=(const MixerEditor&) = delete;

        std::vector<ui::MixerGroup> strips() const override;
        bool is_switched_off(SlotId slot) const override;
        void set_switched_off(SlotId slot, bool switched_off) override;
        float take_strip_peak(SlotId strip) override;
        void remove_microphone(SlotId microphone) override;
        void rewire() override;

    private:
        OpenRig& open_;
};
