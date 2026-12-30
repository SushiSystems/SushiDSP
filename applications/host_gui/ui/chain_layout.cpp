/**************************************************************************/
/* chain_layout.cpp                                                       */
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
 * @file chain_layout.cpp
 * @brief Implements the chain view's layout.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/chain_layout.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace ui
{
    namespace
    {
        /// @brief Holds the size a pedal is drawn at.
        constexpr Vec2 K_PEDAL_SIZE{36.0f, 59.0f};

        /// @brief Holds the size a rack unit is drawn at: as wide as an amplifier's head.
        constexpr Vec2 K_RACK_SIZE{132.0f, 37.0f};

        /// @brief Holds the size an amplifier is drawn at.
        constexpr Vec2 K_AMPLIFIER_SIZE{132.0f, 60.0f};

        /// @brief Holds the size a cabinet is drawn at.
        constexpr Vec2 K_CABINET_SIZE{58.0f, 58.0f};

        /// @brief Holds the free width between two effects of a stage.
        constexpr float K_SPACE = 18.0f;

        /// @brief Holds how far from the middle of a gap a drop still lands in it.
        constexpr Vec2 K_REACH{27.0f, 42.0f};

        /// @brief Holds the width an empty stage of effects keeps.
        constexpr float K_EMPTY_STAGE = 24.0f;

        /// @brief Holds the width of a column that holds a box.
        constexpr float K_BOX_COLUMN = 48.0f;

        /// @brief Holds the width a cable needs to change lanes.
        constexpr float K_TURN = 30.0f;

        /// @brief Holds how far under a lane the cable from amplifier to cabinet runs.
        constexpr float K_SPEAKER_DROP = 44.0f;

        /// @brief Holds half the height of a fixed box.
        constexpr float K_BOX_HALF = 19.0f;

        /// @brief Holds the heights of one chain type, measured from the layout's top.
        struct Heights
        {
                float centre;                 ///< Holds the height of the common line.
                std::array<float, 3> paths;   ///< Holds each path's height.
                std::array<float, 3> cabinets; ///< Holds each cabinet lane's height.
                float direct;                 ///< Holds the direct path's height.
        };

        /// @brief Holds the heights of every chain type, in ChainType order.
        constexpr Heights K_HEIGHTS[] = {
            {146.0f, {146.0f, 0.0f, 0.0f}, {146.0f, 50.0f, 0.0f}, 254.0f},
            {158.0f, {158.0f, 56.0f, 0.0f}, {158.0f, 56.0f, 0.0f}, 258.0f},
            {146.0f, {146.0f, 46.0f, 246.0f}, {146.0f, 46.0f, 246.0f}, 0.0f},
            {110.0f, {56.0f, 164.0f, 0.0f}, {56.0f, 164.0f, 0.0f}, 258.0f}};

        /// @brief Builds a layout column by column.
        class Planner
        {
            public:
                /// @brief Binds the planner to the chain it lays out.
                Planner(const RigTopology& topology, const KindOf& kind_of)
                    : topology_(topology), kind_of_(kind_of), type_(topology.chain_type()),
                      heights_(K_HEIGHTS[static_cast<std::size_t>(type_)])
                {

                }

                /// @brief Lays every column out and strings the cables.
                ChainLayout plan()
                {
                    place_front();
                    place_paths();
                    place_back();
                    return std::move(layout_);
                }

            private:
                /// @brief Returns the size an effect is drawn at.
                Vec2 size_of(SlotId slot) const
                {
                    return kind_of_(slot) == GearKind::Rack ? K_RACK_SIZE : K_PEDAL_SIZE;
                }

                /// @brief Returns the width one lane of effects takes.
                float list_width(const StageAddress& address) const
                {
                    float width = 12.0f;
                    for (const SlotId slot : topology_.stage(address))
                    {
                        width += size_of(slot).x + K_SPACE;
                    }
                    return std::max(K_EMPTY_STAGE, width);
                }

                /// @brief Returns the width of a stage's widest lane; 0 when the type has none.
                float column_width(StageKind kind) const
                {
                    float width = 0.0f;
                    for (std::size_t lane = 0; lane < RigTopology::lane_count(type_, kind); ++lane)
                    {
                        width = std::max(width, list_width({kind, lane}));
                    }
                    return width;
                }

                /// @brief Places a lane of effects and the gaps round them.
                void place_effects(const StageAddress& address, float left, float y)
                {
                    const std::vector<SlotId>& slots = topology_.stage(address);
                    const bool open = topology_.has_room(address);
                    float x = slots.empty() ? left + 0.5f * K_EMPTY_STAGE : left + 6.0f;
                    layout_.gaps.push_back({address, 0, {x, y}, open});
                    for (std::size_t index = 0; index < slots.size(); ++index)
                    {
                        const Vec2 size = size_of(slots[index]);
                        const float width = size.x + K_SPACE;
                        layout_.nodes.push_back({slots[index], address, kind_of_(slots[index]),
                                                 {x + 0.5f * width, y}, size});
                        x += width;
                        layout_.gaps.push_back({address, index + 1, {x, y}, open});
                    }
                }

                /// @brief Places a stage of one slot: its gear, or an empty place.
                void place_single(const StageAddress& address, GearKind kind, Vec2 centre,
                                  Vec2 size)
                {
                    const std::vector<SlotId>& slots = topology_.stage(address);
                    layout_.nodes.push_back(
                        {slots.empty() ? std::nullopt : std::optional<SlotId>(slots.front()),
                         address, kind, centre, size});
                }

                /// @brief Strings one cable.
                void string_cable(CableKind kind, std::vector<Vec2> corners)
                {
                    layout_.cables.push_back({kind, std::move(corners)});
                }

                /// @brief Strings a cable that changes height once, at a given place.
                void string_step(CableKind kind, Vec2 from, Vec2 to, float turn_x)
                {
                    if (std::fabs(from.y - to.y) < 0.5f)
                    {
                        string_cable(kind, {from, to});
                        return;
                    }
                    string_cable(kind, {from, {turn_x, from.y}, {turn_x, to.y}, to});
                }

                /// @brief Places the box the direct path leaves at, when it leaves here.
                void place_direct(DiTap tap)
                {
                    if (topology_.has_di() && topology_.di_tap() == tap)
                    {
                        direct_from_ = {x_ + 0.5f * K_BOX_COLUMN, heights_.paths[0]};
                        layout_.boxes.push_back({ChainBoxKind::Direct, direct_from_});
                        x_ += K_BOX_COLUMN;
                    }
                }

                /// @brief Places everything in front of the paths' own stages.
                void place_front()
                {
                    const Vec2 tuner{K_BOX_HALF + 1.0f, heights_.centre};
                    layout_.boxes.push_back({ChainBoxKind::Tuner, tuner});
                    x_ = K_BOX_COLUMN;
                    const std::size_t inputs = RigTopology::lane_count(type_, StageKind::Input);
                    entry_ = tuner;
                    if (inputs > 1)
                    {
                        turn_x_ = x_ + 0.4f * K_TURN;
                        x_ += K_TURN;
                    }
                    place_direct(DiTap::Input);
                    for (std::size_t lane = 0; lane < inputs; ++lane)
                    {
                        place_effects({StageKind::Input, lane}, x_,
                                      inputs > 1 ? heights_.paths[lane] : heights_.centre);
                    }
                    x_ += column_width(StageKind::Input);
                    if (RigTopology::lane_count(type_, StageKind::Shared) > 0)
                    {
                        const Vec2 split{x_ + 0.5f * K_BOX_COLUMN, heights_.centre};
                        layout_.boxes.push_back({ChainBoxKind::Split, split});
                        x_ += K_BOX_COLUMN;
                        place_effects({StageKind::Shared, 0}, x_, heights_.centre);
                        x_ += column_width(StageKind::Shared);
                        turn_x_ = x_ + 0.4f * K_TURN;
                        x_ += K_TURN;
                    }
                }

                /// @brief Places the paths: effects, amplifier, loop, cabinet, effects behind it.
                void place_paths()
                {
                    const std::size_t paths = RigTopology::path_count(type_);
                    const std::size_t lanes = RigTopology::lane_count(type_, StageKind::Cabinet);
                    for (std::size_t path = 0; path < paths; ++path)
                    {
                        place_effects({StageKind::Preamp, path}, x_, heights_.paths[path]);
                    }
                    x_ += column_width(StageKind::Preamp);
                    place_direct(DiTap::Effects);
                    const float amplifier_x = x_ + 10.0f + 0.5f * K_AMPLIFIER_SIZE.x;
                    const float loop_x = amplifier_x + 0.5f * K_AMPLIFIER_SIZE.x + 6.0f;
                    const float cabinet_x = loop_x + column_width(StageKind::Loop) + 48.0f;
                    x_ = cabinet_x + 0.5f * K_CABINET_SIZE.x + 6.0f;
                    if (lanes > 1)
                    {
                        x_ += 24.0f;
                    }
                    for (std::size_t path = 0; path < paths; ++path)
                    {
                        const float y = heights_.paths[path];
                        place_single({StageKind::Amplifier, path}, GearKind::Amplifier,
                                     {amplifier_x, y}, K_AMPLIFIER_SIZE);
                        place_effects({StageKind::Loop, path}, loop_x, y);
                        string_path(path, {amplifier_x, y}, loop_x, cabinet_x);
                    }
                    for (std::size_t lane = 0; lane < lanes; ++lane)
                    {
                        const float y = heights_.cabinets[lane];
                        place_single({StageKind::Cabinet, lane}, GearKind::Cabinet, {cabinet_x, y},
                                     K_CABINET_SIZE);
                        place_effects({StageKind::CabinetEffects, lane}, x_, y);
                        if (lanes > 1 && topology_.is_lane_routed(lane))
                        {
                            layout_.badges.push_back({lane, {x_ - 14.0f, y}});
                        }
                    }
                    cabinet_x_ = cabinet_x;
                    x_ += column_width(StageKind::CabinetEffects) + K_TURN;
                }

                /// @brief Strings one path from the split through its amplifier to its cabinets.
                void string_path(std::size_t path, Vec2 amplifier, float loop_x, float cabinet_x)
                {
                    const CableKind kind = path == 0 ? CableKind::First : CableKind::Other;
                    // Only the first path draws the line it shares with the others.
                    const Vec2 from = path == 0 ? entry_ : Vec2{turn_x_, heights_.centre};
                    string_step(kind, from, amplifier, turn_x_);
                    const std::vector<SlotId>& loop = topology_.stage({StageKind::Loop, path});
                    if (!loop.empty())
                    {
                        const float last = loop_x + list_width({StageKind::Loop, path}) - 6.0f -
                                           0.5f * (size_of(loop.back()).x + K_SPACE);
                        string_cable(kind, {amplifier, {last, amplifier.y}});
                    }
                    const float under = amplifier.y + K_SPEAKER_DROP;
                    string_cable(kind, {amplifier, {amplifier.x, under}, {cabinet_x, under},
                                        {cabinet_x, amplifier.y}});
                    // A single path's second cabinet branches off the first one's cable.
                    const bool branches = RigTopology::path_count(type_) == 1 &&
                                          topology_.is_lane_routed(1);
                    if (branches)
                    {
                        const float turn = cabinet_x - 0.5f * K_CABINET_SIZE.x - 14.0f;
                        string_cable(kind, {{turn, under}, {turn, heights_.cabinets[1]},
                                            {cabinet_x, heights_.cabinets[1]}});
                    }
                }

                /// @brief Places the mixer, the direct path and the effects behind the mixer.
                void place_back()
                {
                    if (topology_.has_di())
                    {
                        // The effects of the direct path stand between its two ends.
                        const float held = list_width({StageKind::DirectInput, 0});
                        x_ = std::max(x_, direct_from_.x + held);
                    }
                    const Vec2 mixer{x_ + 0.5f * K_BOX_COLUMN, heights_.centre};
                    const float turn = x_ - 0.4f * K_TURN;
                    // The first path is strung last, so its colour covers the line they share.
                    for (std::size_t lane = RigTopology::lane_count(type_, StageKind::Cabinet);
                         lane-- > 0;)
                    {
                        const bool other = RigTopology::path_of_cabinet(type_, lane) > 0;
                        if (topology_.is_lane_routed(lane))
                        {
                            string_step(other ? CableKind::Other : CableKind::First,
                                        {cabinet_x_, heights_.cabinets[lane]}, mixer, turn);
                        }
                    }
                    if (topology_.has_di())
                    {
                        const StageAddress stage{StageKind::DirectInput, 0};
                        string_cable(CableKind::Direct,
                                     {direct_from_, {direct_from_.x, heights_.direct},
                                      {mixer.x, heights_.direct}, mixer});
                        const float middle = 0.5f * (direct_from_.x + mixer.x);
                        place_effects(stage, middle - 0.5f * list_width(stage), heights_.direct);
                    }
                    layout_.boxes.push_back({ChainBoxKind::Mixer, mixer});
                    x_ += K_BOX_COLUMN;
                    place_effects({StageKind::Master, 0}, x_, heights_.centre);
                    x_ += column_width(StageKind::Master) + 12.0f;
                    layout_.output = {x_ + 14.0f, heights_.centre};
                    string_cable(CableKind::First, {mixer, {x_, heights_.centre}});
                    layout_.width = x_ + 30.0f;
                }

                const RigTopology& topology_;
                const KindOf& kind_of_;
                const ChainType type_;
                const Heights& heights_;
                ChainLayout layout_;
                float x_ = 0.0f;
                float turn_x_ = 0.0f;
                float cabinet_x_ = 0.0f;
                Vec2 entry_{0.0f, 0.0f};
                Vec2 direct_from_{0.0f, 0.0f};
        };
    } // namespace

    ChainLayout lay_out_chain(const RigTopology& topology, const KindOf& kind_of)
    {
        return Planner(topology, kind_of).plan();
    }

    std::optional<std::size_t> node_at(const ChainLayout& layout, Vec2 point)
    {
        for (std::size_t index = 0; index < layout.nodes.size(); ++index)
        {
            const ChainNode& node = layout.nodes[index];
            if (std::fabs(point.x - node.centre.x) <= 0.5f * node.size.x &&
                std::fabs(point.y - node.centre.y) <= 0.5f * node.size.y)
            {
                return index;
            }
        }
        return std::nullopt;
    }

    std::optional<std::size_t> gap_at(const ChainLayout& layout, Vec2 point)
    {
        std::optional<std::size_t> nearest;
        float reach = K_REACH.x;
        for (std::size_t index = 0; index < layout.gaps.size(); ++index)
        {
            const ChainGap& gap = layout.gaps[index];
            const float across = std::fabs(point.x - gap.centre.x);
            if (gap.open && across < reach && std::fabs(point.y - gap.centre.y) <= K_REACH.y)
            {
                nearest = index;
                reach = across;
            }
        }
        return nearest;
    }

    bool is_clear(const ChainLayout& layout, Vec2 point)
    {
        const bool beside = std::any_of(
            layout.gaps.begin(), layout.gaps.end(),
            [point](const ChainGap& gap)
            {
                return rect_around(gap.centre, {2.0f * K_REACH.x, 2.0f * K_REACH.y}).holds(point);
            });
        const bool on_gear =
            std::any_of(layout.nodes.begin(), layout.nodes.end(),
                        [point](const ChainNode& node)
                        {
                            return rect_around(node.centre, node.size).inset(-8.0f).holds(point);
                        });
        return !beside && !on_gear;
    }
} // namespace ui
