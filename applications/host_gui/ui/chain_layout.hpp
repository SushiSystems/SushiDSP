/**************************************************************************/
/* chain_layout.hpp                                                       */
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
 * @file chain_layout.hpp
 * @brief Declares where the chain view draws each piece of gear, drop place and cable.
 * @author Mustafa Garip & Sushi Systems
 * @see applications/host_gui/ui/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <vector>

#include "rig_topology.hpp"
#include "ui/geometry.hpp"

namespace ui
{
    /// @brief Holds the height every chain is laid out in, in design units.
    inline constexpr float K_CHAIN_HEIGHT = 298.0f;

    /// @brief Names the fixed boxes of a chain.
    enum class ChainBoxKind : std::uint8_t
    {
        Tuner, /**< The rig's input. */
        Split, /**< Where the paths part. */
        Direct, /**< Where the direct path leaves. */
        Mixer  /**< Where everything meets. */
    };

    /// @brief Counts the kinds of fixed box.
    inline constexpr std::size_t K_CHAIN_BOX_KIND_COUNT =
        static_cast<std::size_t>(ChainBoxKind::Mixer) + 1;

    /// @brief Names what a cable carries, which decides its colour.
    enum class CableKind : std::uint8_t
    {
        First, /**< The first path and everything outside the paths. */
        Other, /**< A second or third path. */
        Direct /**< The direct path. */
    };

    /// @brief Holds one stage's gear or an empty place for it, by its centre and size.
    struct ChainNode
    {
            std::optional<SlotId> slot;            ///< Holds the slot; empty for a free place.
            StageAddress address;                  ///< Holds the stage.
            GearKind kind = GearKind::Pedal;       ///< Holds the gear the place takes.
            Vec2 centre{0.0f, 0.0f};               ///< Holds the centre.
            Vec2 size{0.0f, 0.0f};                 ///< Holds the width and the height.
    };

    /// @brief Holds a place between two effects where another one can go.
    struct ChainGap
    {
            StageAddress address;    ///< Holds the stage.
            std::size_t index = 0;   ///< Holds the place in the stage.
            Vec2 centre{0.0f, 0.0f}; ///< Holds the centre.
            bool open = false;       ///< True when the stage has a free slot.
    };

    /// @brief Holds one cable as the corners it turns at.
    struct ChainCable
    {
            CableKind kind = CableKind::First; ///< Holds what it carries.
            std::vector<Vec2> corners;         ///< Holds its ends and turns, in signal order.
    };

    /// @brief Holds one fixed box.
    struct ChainBox
    {
            ChainBoxKind kind = ChainBoxKind::Tuner; ///< Holds what it is.
            Vec2 centre{0.0f, 0.0f};                 ///< Holds the centre.
    };

    /// @brief Holds the number drawn beside a cabinet when the chain has several.
    struct ChainBadge
    {
            std::size_t lane = 0;    ///< Holds the cabinet's lane.
            Vec2 centre{0.0f, 0.0f}; ///< Holds the centre.
    };

    /// @brief Holds a whole chain, in design units from its top-left corner.
    struct ChainLayout
    {
            std::vector<ChainCable> cables; ///< Holds the cables, drawn first.
            std::vector<ChainNode> nodes;   ///< Holds the gear and the empty places.
            std::vector<ChainGap> gaps;     ///< Holds the places between effects.
            std::vector<ChainBox> boxes;    ///< Holds the fixed boxes.
            std::vector<ChainBadge> badges; ///< Holds the cabinet numbers.
            Vec2 output{0.0f, 0.0f};        ///< Holds where the chain leaves.
            float width = 0.0f;             ///< Holds the width.
    };

    /// @brief Reads what gear a slot of the chain holds.
    using KindOf = std::function<GearKind(SlotId slot)>;

    /// @brief Lays a rig's chain out from left to right, the lanes of a stage one above the other.
    /// @param kind_of Tells the rack units, which lie, from the pedals, which stand.
    ChainLayout lay_out_chain(const RigTopology& topology, const KindOf& kind_of);

    /// @brief Finds the gear or the empty place under a point.
    /// @return The index in ChainLayout::nodes, or nullopt.
    std::optional<std::size_t> node_at(const ChainLayout& layout, Vec2 point);

    /// @brief Finds the nearest open gap within reach of a point.
    /// @return The index in ChainLayout::gaps, or nullopt.
    std::optional<std::size_t> gap_at(const ChainLayout& layout, Vec2 point);

    /// @brief Tells whether a point is clear of all gear and of the places beside it.
    bool is_clear(const ChainLayout& layout, Vec2 point);
} // namespace ui
