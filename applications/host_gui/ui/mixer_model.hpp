/**************************************************************************/
/* mixer_model.hpp                                                        */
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
 * @file mixer_model.hpp
 * @brief Declares the mixer as data: its groups, their strips and the slots that hold the controls.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "rig_shape.hpp"
#include "rig_topology.hpp"
#include "ui/geometry.hpp"

namespace ui
{
    /// @brief Names what one strip of the mixer stands for.
    enum class MixerStripKind : std::uint8_t
    {
        Cabinet,        /**< A cabinet's own output. */
        Line,           /**< A path with no cabinet, heard as a line signal. */
        Microphone,     /**< One microphone. */
        FarMicrophones, /**< The sum of a room's far microphones. */
        Listener,       /**< What a listener standing in the room hears. */
        Direct,         /**< The direct path. */
        Master          /**< The whole rig. */
    };

    /// @brief Counts the kinds of strip.
    inline constexpr std::size_t K_MIXER_STRIP_KIND_COUNT =
        static_cast<std::size_t>(MixerStripKind::Master) + 1;

    /// @brief Names what a group of strips shares.
    enum class MixerGroupKind : std::uint8_t
    {
        Cabinets, /**< The cabinets' own outputs. */
        Room,     /**< Everything heard in one room. */
        Direct,   /**< The direct path. */
        Master    /**< The rig's output. */
    };

    /// @brief Counts the kinds of group.
    inline constexpr std::size_t K_MIXER_GROUP_KIND_COUNT =
        static_cast<std::size_t>(MixerGroupKind::Master) + 1;

    /// @brief Names where mute and solo live: one input of one bus.
    struct MixerFlags
    {
            SlotId bus = 0;        ///< Holds the bus.
            std::size_t input = 0; ///< Holds the bus input.

            /// @brief Names the bus's parameter that mutes the input.
            std::string mute_id() const;

            /// @brief Names the bus's parameter that solos the input.
            std::string solo_id() const;
    };

    /// @brief Holds one strip: its label, the slot with its level and the place of its flags.
    struct MixerStrip
    {
            MixerStripKind kind = MixerStripKind::Master; ///< Holds what the strip stands for.
            std::string label;                            ///< Holds the name above the strip.
            SlotId strip = 0;                 ///< Holds the slot with the level and the pan.
            bool stereo = false;              ///< True when that slot is a stereo strip.
            std::optional<SlotId> microphone; ///< Holds the microphone's slot, for a microphone.
            bool far = false;                 ///< True for a microphone on its room's far strip.
            std::optional<MixerFlags> flags;  ///< Holds the place of mute and solo.
            std::optional<SlotId> power;      ///< Holds the slot of its power; none for the master.
    };

    /// @brief Holds the strips that share one bus.
    struct MixerGroup
    {
            MixerGroupKind kind = MixerGroupKind::Master; ///< Holds what the strips share.
            std::size_t room = 0;            ///< Holds the room's number, for a Room group.
            std::optional<MixerFlags> flags; ///< Holds the mute and solo of the whole bus.
            std::optional<SlotId> power;     ///< Holds the slot to switch off for the whole group.
            std::vector<MixerStrip> strips;  ///< Holds the strips, in the order they are drawn.
    };

    /// @brief Lists the mixer in the order it is drawn: the cabinets, each room, the direct path
    /// and the master.
    /// @param topology The chain, which says which lanes carry a cabinet.
    /// @param slots The hidden slots as the applier last wired them.
    /// @return The groups; empty when the rig holds no gear.
    std::vector<MixerGroup> mixer_groups(const RigTopology& topology, const HiddenSlots& slots);

    /// @brief Finds where the direct path's mute and solo live.
    /// @return The place, or nullopt for a chain without a direct path.
    std::optional<MixerFlags> direct_flags(const HiddenSlots& slots);
} // namespace ui
