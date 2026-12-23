/**************************************************************************/
/* rig_topology.hpp                                                       */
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
 * @file rig_topology.hpp
 * @brief Declares the rig's chain model: its type, its stages and its cabinets' rooms.
 * @author Mustafa Garip & Sushi Systems
 * @see docs/design/GUI_UX_REDESIGN/RIG_MODEL.md
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

#include "gear_kind.hpp"
#include "ui/geometry.hpp"

/// @brief The rig's chain shape: one amplifier path, a split into two or three, or two paths that
/// each take an input channel of their own.
enum class ChainType : std::uint8_t
{
    Single,
    TwoWay,
    ThreeWay,
    Parallel
};

/// @brief Names a stage of the chain, in signal order.
enum class StageKind : std::uint8_t
{
    Input,          /**< Effects before the signal splits. */
    Shared,         /**< Effects between the split and the paths. */
    Preamp,         /**< Effects in front of a path's amplifier. */
    Amplifier,      /**< A path's amplifier. */
    Loop,           /**< Effects in a path's effects loop. */
    Cabinet,        /**< One cabinet. */
    CabinetEffects, /**< Effects after one cabinet. */
    DirectInput,    /**< Effects on the direct path. */
    Master          /**< Effects after the mixer. */
};

/// @brief Counts the stage kinds.
inline constexpr std::size_t K_STAGE_KIND_COUNT = 9;

/// @brief Names where the direct path leaves the chain.
enum class DiTap : std::uint8_t
{
    Input,  /**< At the rig's input, before any effect. */
    Effects /**< After the first path's effects, in front of its amplifier. */
};

/// @brief Names one stage: its kind, and the lane when the kind has several.
struct StageAddress
{
        StageKind kind = StageKind::Preamp; ///< Holds the kind.

        /// @brief Holds the lane: a path for the stages up to Loop, a cabinet for the two after it.
        std::size_t lane = 0;
};

/// @brief Reports whether two addresses name the same stage.
inline bool operator==(const StageAddress& left, const StageAddress& right) noexcept
{
    return left.kind == right.kind && left.lane == right.lane;
}

/// @brief Names a stage that closed and what it held.
struct ClosedStage
{
        StageAddress address;          ///< Holds the stage.
        std::vector<ui::SlotId> slots; ///< Holds the slots that left the chain; may be empty.
};

/// @brief Reports what a chain-type switch did, so the caller can act on the slots it names.
struct ChainTypeChange
{
        std::vector<ClosedStage> closed;  ///< Holds the stages that closed.
        std::vector<StageAddress> opened; ///< Holds the stages that opened, each empty.
};

/// @brief Owns the chain type, the slots of every stage and the room of every cabinet.
///
/// Lane 0 is the main path. It exists under every chain type and keeps its gear across every
/// switch; the paths beside it open empty and hand their slots back when they close.
class RigTopology
{
    public:
        using SlotId = ui::SlotId;

        /// @brief Bounds the paths, the cabinets and the rooms of a rig.
        static constexpr std::size_t K_MAX_LANES = 3;

        /// @brief Reports how many amplifier paths a chain type opens.
        static std::size_t path_count(ChainType type) noexcept;

        /// @brief Reports how many lanes a chain type opens for a stage kind; 0 when it has none.
        static std::size_t lane_count(ChainType type, StageKind kind) noexcept;

        /// @brief Reports how many slots one lane of a stage takes under a chain type.
        static std::size_t capacity(ChainType type, StageKind kind) noexcept;

        /// @brief Reports whether a stage takes gear of a kind.
        static bool accepts(StageKind stage, GearKind gear) noexcept;

        /// @brief Names the path that feeds a cabinet lane under a chain type.
        static std::size_t path_of_cabinet(ChainType type, std::size_t lane) noexcept;

        /// @brief Reads the active chain type.
        ChainType chain_type() const noexcept;

        /// @brief Switches the chain type, keeping the main path and emptying the lanes that close.
        /// @throws std::runtime_error when the new type has no place for the main path's effects;
        /// the topology is then unchanged.
        ChainTypeChange set_chain_type(ChainType type);

        /// @brief Lists every stage the active chain type opens, in signal order.
        std::vector<StageAddress> stages() const;

        /// @brief Reads one stage's slots, in signal order; empty for a stage that is not open.
        const std::vector<SlotId>& stage(const StageAddress& address) const;

        /// @brief Reports whether the active chain type opens a stage.
        bool is_open(const StageAddress& address) const noexcept;

        /// @brief Reports whether a stage is open and has a free slot.
        bool has_room(const StageAddress& address) const noexcept;

        /// @brief Inserts a slot into a stage at a clamped index.
        /// @return False when the stage is not open or is full.
        bool insert(const StageAddress& address, std::size_t index, SlotId slot);

        /// @brief Places a slot behind everything one path already holds: in the last stage it has
        /// reached, or the next one that takes the gear.
        /// @param lane The path, and the cabinet lane of the same number.
        /// @return False when no stage from there on takes it.
        bool append(std::size_t lane, SlotId slot, GearKind gear);

        /// @brief Moves a held slot to a stage.
        /// @param index Where to insert in the list the slot has already left.
        /// @return False when the slot is not held, or the stage is not open or is full.
        bool move(SlotId slot, const StageAddress& address, std::size_t index);

        /// @brief Exchanges the places of two held slots.
        /// @return False when either is not held.
        bool swap(SlotId first, SlotId second);

        /// @brief Removes a held slot.
        /// @return False when no stage holds it.
        bool remove(SlotId slot);

        /// @brief Puts another slot in a held slot's place.
        /// @return False when no stage holds `from`.
        bool replace(SlotId from, SlotId to);

        /// @brief Finds the stage that holds a slot.
        std::optional<StageAddress> find(SlotId slot) const;

        /// @brief Lists every slot the rig routes, stage by stage.
        std::vector<SlotId> active_slots() const;

        /// @brief Reports whether a cabinet lane carries a signal to the mixer: every lane that
        /// holds gear, every split path's lane, and a single path's first one, cabinet or not.
        bool is_lane_routed(std::size_t lane) const noexcept;

        /// @brief Reads where the direct path leaves the chain.
        DiTap di_tap() const noexcept;

        /// @brief Sets where the direct path leaves the chain.
        void set_di_tap(DiTap tap) noexcept;

        /// @brief Reports whether the active chain type carries a direct path.
        bool has_di() const noexcept;

        /// @brief Reads the room a cabinet lane stands in.
        std::size_t cabinet_room(std::size_t lane) const noexcept;

        /// @brief Puts a cabinet lane in a room.
        /// @param room A room that is open, or room_count() to open another.
        /// @return False when there is no such lane or room.
        bool set_cabinet_room(std::size_t lane, std::size_t room) noexcept;

        /// @brief Counts the rooms, 1 at least.
        std::size_t room_count() const noexcept;

        /// @brief Closes every room no cabinet stands in and numbers the rest without gaps.
        /// @return The former number of each room that stays, in the new order.
        std::vector<std::size_t> close_empty_rooms();

        /// @brief Builds a single-path topology from slots in signal order, for a preset that names
        /// no stage.
        /// @param order The slots and the kind of each.
        /// @throws std::runtime_error when a slot finds no stage left for its kind.
        static RigTopology
        from_linear_order(const std::vector<std::pair<SlotId, GearKind>>& order);

    private:
        /// @brief Returns the position of a stage's list in lists_.
        static std::size_t position(const StageAddress& address) noexcept;

        ChainType type_ = ChainType::Single;
        DiTap di_tap_ = DiTap::Input;
        std::array<std::vector<SlotId>, K_STAGE_KIND_COUNT * K_MAX_LANES> lists_;
        std::array<std::size_t, K_MAX_LANES> rooms_{};
};
