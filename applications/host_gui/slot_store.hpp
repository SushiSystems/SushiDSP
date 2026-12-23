/**************************************************************************/
/* slot_store.hpp                                                         */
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
 * @file slot_store.hpp
 * @brief Declares the rig's slots and edges as plain data, with the edits on them.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "ui/geometry.hpp"

/// @brief Holds a rig's slots, their order and the edges between them. It knows no node and
/// publishes nothing. GUI thread only.
class SlotStore
{
    public:
        using SlotId = ui::SlotId;

        /// @brief Holds what a slot was given.
        struct Slot
        {
                std::string descriptor_id;               ///< Holds the product's id.
                std::map<std::string, float> parameters; ///< Holds each parameter's value.
                std::string cabinet_path;                ///< Holds the impulse response's file.
                bool bypassed = false;                   ///< Marks the slot bypassed.
                std::uint32_t input_channel = 0; ///< Holds the host channel a root slot reads.
        };

        /// @brief Holds one edge with the ports it joins.
        struct Edge
        {
                SlotId from;                 ///< Holds the upstream slot.
                SlotId to;                   ///< Holds the downstream slot.
                std::uint32_t from_port = 0; ///< Holds the upstream output port.
                std::uint32_t to_port = 0;   ///< Holds the downstream input port.
        };

        /// @brief Names the slot a branch ends on.
        struct BranchEnd
        {
                SlotId slot;  ///< Holds the slot.
                bool is_join; ///< Marks a slot two or more edges enter.
        };

        /// @brief Adds an unconnected slot after the others.
        /// @return The slot's id, never given twice before clear().
        SlotId add(const std::string& descriptor_id, std::map<std::string, float> parameters);

        /// @brief Finds a slot.
        /// @return The slot, or nullptr when it is not live.
        Slot* find(SlotId slot);

        /// @brief Finds a slot.
        /// @return The slot, or nullptr when it is not live.
        const Slot* find(SlotId slot) const;

        /// @brief Lists the live slots in chain order.
        const std::vector<SlotId>& order() const noexcept;

        /// @brief Lists the edges in the order they were connected.
        const std::vector<Edge>& edges() const noexcept;

        /// @brief Joins two slots; an edge the store holds is not added again.
        void connect(const Edge& edge);

        /// @brief Drops every edge from one slot to another.
        void disconnect(SlotId from, SlotId to);

        /// @brief Drops every edge.
        void clear_edges();

        /// @brief Drops a slot and its edges, and joins the neighbors of a slot inside a chain.
        void remove(SlotId slot);

        /// @brief Feeds a slot from the one before it in the chain order.
        void chain_last(SlotId slot);

        /// @brief Moves a slot in front of another one, or to the chain's front for nullopt, and
        /// rewires the edges the move changes.
        void move_before(SlotId moved, std::optional<SlotId> following);

        /// @brief Moves a slot in front of another one in the order alone.
        void order_before(SlotId moved, SlotId following);

        /// @brief Lists the slots with an edge into one, in connection order.
        std::vector<SlotId> upstream_of(SlotId slot) const;

        /// @brief Lists the slots one has an edge into, in connection order.
        std::vector<SlotId> downstream_of(SlotId slot) const;

        /// @brief Walks from a branch's first slot to the first one that two edges enter, or that
        /// does not feed exactly one slot.
        BranchEnd branch_end(SlotId start) const;

        /// @brief Drops everything and numbers the next slot zero.
        void clear();

    private:
        /// @brief Drops every edge touching a slot and joins its last upstream neighbor to its last
        /// downstream one, port to port.
        void detach(SlotId slot);

        std::unordered_map<SlotId, Slot> slots_;
        std::vector<Edge> edges_;
        std::vector<SlotId> order_;
        SlotId next_id_ = 0;
};
