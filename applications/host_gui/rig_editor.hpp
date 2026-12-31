/**************************************************************************/
/* rig_editor.hpp                                                         */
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
 * @file rig_editor.hpp
 * @brief Declares the editor of the rig on show, put together from the editors of its parts.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <string>

#include "audio_files.hpp"
#include "cabinet_fitter.hpp"
#include "chain_editor.hpp"
#include "mixer_editor.hpp"
#include "open_rig.hpp"
#include "room_editor.hpp"

/// @brief Puts the editors of one rig together: its chain, its cabinets, its rooms and its mixer.
/// A refused edit leaves the rig as it was and its reason in chain().error(). Every call but the
/// constructor needs a rig open()ed before it. GUI thread only.
class RigEditor final
{
    public:
        using SlotId = OpenRig::SlotId;

        /// @brief Binds the editor to the recorded impulse response a new 4x12 plays.
        /// @param default_cabinet_path The file; a cabinet is computed when it cannot be read.
        /// @param files Tells whether that file is there; it outlives the editor.
        explicit RigEditor(
            std::string default_cabinet_path,
            const SushiDSP::host::AudioFiles& files = SushiDSP::host::disk_audio_files());

        RigEditor(const RigEditor&) = delete;
        RigEditor& operator=(const RigEditor&) = delete;

        /// @brief Takes a rig over, with nothing selected and no question open.
        /// @param rig The rig every later edit goes to; it outlives them.
        /// @return A line to show the person, or "" when there is nothing to say.
        std::string open(RigController& rig);

        /// @brief Gives an empty rig an overdrive, an amplifier and a cabinet to start from.
        void place_starter_gear();

        /// @brief Reads the hidden slots: the mixer's and the rooms'.
        const HiddenSlots& hidden() const noexcept;

        /// @brief Returns the edits of the chain.
        ChainEdits& chain() noexcept;

        /// @brief Returns the question whether an amplifier takes its own cabinet.
        CabinetOffers& cabinets() noexcept;

        /// @brief Returns the edits of the rooms.
        RoomEdits& rooms() noexcept;

        /// @brief Returns the strips and the edits of them.
        MixerDesk& mixer() noexcept;

    private:
        OpenRig open_;
        CabinetFitter cabinets_;
        ChainEditor chain_;
        RoomEditor rooms_;
        MixerEditor mixer_;
};
