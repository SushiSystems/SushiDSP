/**************************************************************************/
/* rig_shape_codec.cpp                                                    */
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
 * @file rig_shape_codec.cpp
 * @brief Implements the reading and the writing of a rig's shape.
 * @author Mustafa Garip & Sushi Systems
 */

#include "rig_shape_codec.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include <SushiDSP/foundation/log/log.hpp>

#include "host_gui_log_category.hpp"
#include "room_codec.hpp"
#include "slot_codec.hpp"

namespace
{
    using nlohmann::json;
    using ui::SlotId;

    /// @brief Names each chain type as a preset writes it, ordered as ChainType.
    constexpr const char* K_CHAIN_WORDS[] = {"single", "two_way", "three_way", "parallel"};

    /// @brief Names each tap of the direct path as a preset writes it, ordered as DiTap.
    constexpr const char* K_TAP_WORDS[] = {"input", "effects"};

    /// @brief Names each stage as a preset writes it, ordered as StageKind.
    constexpr const char* K_STAGE_WORDS[] = {
        "input",   "shared",          "preamp",       "amplifier", "loop",
        "cabinet", "cabinet_effects", "direct_input", "master"};

    /// @brief Returns what a word of a table stands for, or nothing for a word it does not hold.
    template <typename Enum, std::size_t N>
    std::optional<Enum> find_word(const char* const (&words)[N], const std::string& word)
    {
        for (std::size_t index = 0; index < N; ++index)
        {
            if (word == words[index])
            {
                return static_cast<Enum>(index);
            }
        }
        return std::nullopt;
    }

    /// @brief Reads a member that holds a word of a table. Without the member it is the first word;
    /// so is a word the table does not hold, with a warning.
    template <typename Enum, std::size_t N>
    Enum word_at(const json& object, const char* key, const char* const (&words)[N])
    {
        const std::string word = object.value(key, std::string(words[0]));
        const std::optional<Enum> value = find_word<Enum>(words, word);
        if (!value.has_value())
        {
            SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY, "the preset's {} '{}' is unknown; '{}' is used",
                        key, word, words[0]);
        }
        return value.value_or(static_cast<Enum>(0));
    }

    /// @brief Reads the stage a row names, or nothing, with a warning, for a word no stage has.
    std::optional<StageAddress> stage_at(const json& row)
    {
        const std::string word = row.value("stage", std::string());
        const std::optional<StageKind> kind = find_word<StageKind>(K_STAGE_WORDS, word);
        if (!kind.has_value())
        {
            SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                        "the preset's stage '{}' is unknown; its gear is dropped", word);
            return std::nullopt;
        }
        return StageAddress{*kind, row.value("lane", std::size_t{0})};
    }

    /// @brief Writes one slot as its node id, or null.
    json slot_to_json(const std::optional<SlotId>& slot, const PresetIdBySlot& ids)
    {
        const auto found = slot.has_value() ? ids.find(*slot) : ids.end();
        return found == ids.end() ? json() : json(found->second);
    }

    /// @brief Writes a list of slots as their node ids.
    json slots_to_json(const std::vector<SlotId>& slots, const PresetIdBySlot& ids)
    {
        json list = json::array();
        for (const SlotId slot : slots)
        {
            if (ids.count(slot) != 0)
            {
                list.push_back(slot_to_json(slot, ids));
            }
        }
        return list;
    }

    /// @brief Reads the slot a value names, when the preset holds that node.
    std::optional<SlotId> slot_of(const json& value, const SlotByPresetId& slots)
    {
        const auto found = value.is_number_integer() ? slots.find(value.get<int>()) : slots.end();
        return found == slots.end() ? std::nullopt : std::optional<SlotId>(found->second);
    }

    /// @brief Reads the slot a member of an object names.
    std::optional<SlotId> slot_at(const json& object, const char* key, const SlotByPresetId& slots)
    {
        return object.contains(key) ? slot_of(object.at(key), slots) : std::nullopt;
    }

    /// @brief Reads the list of slots a member of an object names.
    std::vector<SlotId> slots_at(const json& object, const char* key, const SlotByPresetId& slots)
    {
        std::vector<SlotId> result;
        for (const json& value : object.value(key, json::array()))
        {
            if (const std::optional<SlotId> slot = slot_of(value, slots))
            {
                result.push_back(*slot);
            }
        }
        return result;
    }

    /// @brief Writes one room's hidden slots.
    json room_to_json(const RoomSlots& room, const PresetIdBySlot& ids)
    {
        json object;
        object["room"] = slot_to_json(room.room, ids);
        object["listener_strip"] = slot_to_json(room.listener_strip, ids);
        object["bus"] = slot_to_json(room.bus, ids);
        object["room_sum"] = slot_to_json(room.room_sum, ids);
        object["room_strip"] = slot_to_json(room.room_strip, ids);
        object["bus_feeders"] = slots_to_json(room.bus_feeders, ids);
        object["room_sum_feeders"] = slots_to_json(room.room_sum_feeders, ids);
        object["microphones"] = json::array();
        for (const MicrophoneSlots& microphone : room.microphones)
        {
            object["microphones"].push_back(
                {{"microphone", slot_to_json(microphone.microphone, ids)},
                 {"strip", slot_to_json(microphone.strip, ids)}});
        }
        return object;
    }

    /// @brief Reads one room's hidden slots; format 2 held the same members beside the mixer's.
    RoomSlots room_from_json(const json& object, const SlotByPresetId& slots)
    {
        RoomSlots room;
        room.room = slot_at(object, "room", slots);
        room.listener_strip = slot_at(object, "listener_strip", slots);
        room.bus = slot_at(object, "bus", slots);
        room.room_sum = slot_at(object, "room_sum", slots);
        room.room_strip = slot_at(object, "room_strip", slots);
        room.bus_feeders = slots_at(object, "bus_feeders", slots);
        room.room_sum_feeders = slots_at(object, "room_sum_feeders", slots);
        for (const json& row : object.value("microphones", json::array()))
        {
            const std::optional<SlotId> microphone = slot_at(row, "microphone", slots);
            const std::optional<SlotId> strip = slot_at(row, "strip", slots);
            if (microphone.has_value() && strip.has_value())
            {
                room.microphones.push_back({*microphone, *strip});
            }
        }
        return room;
    }

    /// @brief Reads the mixer's hidden slots both formats hold under the same names.
    void read_mixer(const json& object, const SlotByPresetId& slots, HiddenSlots& hidden)
    {
        hidden.di_strip = slot_at(object, "di_strip", slots);
        hidden.amp_bus = slot_at(object, "amp_bus", slots);
        hidden.master_strip = slot_at(object, "master_strip", slots);
        hidden.amp_bus_feeders = slots_at(object, "amp_bus_feeders", slots);
    }

    /// @brief Warns about slots that found no place in the chain.
    void warn_dropped(std::size_t dropped)
    {
        if (dropped > 0)
        {
            SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                        "{} slot(s) of the preset found no place in the chain and were dropped",
                        dropped);
        }
    }

    /// @brief Writes where a resting cabinet stood, its room's rows under the ids they had.
    json resting_cabinet_to_json(const RestingCabinet& cabinet)
    {
        json object = {{"id", cabinet.id},
                       {"room", arrangement_to_json(cabinet.room, PresetIdBySlot{})},
                       {"stood_alone", cabinet.stood_alone},
                       {"microphones", json::array()}};
        if (cabinet.strip.has_value())
        {
            write_slot(*cabinet.strip, object["strip"]);
        }
        for (const RestingMicrophone& microphone : cabinet.microphones)
        {
            json row = {{"id", microphone.id}};
            write_slot(microphone.microphone, row["microphone"]);
            write_slot(microphone.strip, row["strip"]);
            object["microphones"].push_back(row);
        }
        return object;
    }

    /// @brief Reads what resting_cabinet_to_json() wrote.
    RestingCabinet resting_cabinet_from_json(const json& object)
    {
        RestingCabinet cabinet;
        cabinet.id = object.at("id").get<std::uint64_t>();
        cabinet.room = arrangement_from_json(object.at("room"), SlotByPresetId{});
        cabinet.stood_alone = object.value("stood_alone", false);
        if (object.contains("strip"))
        {
            cabinet.strip = slot_from_json(object.at("strip"));
        }
        for (const json& row : object.value("microphones", json::array()))
        {
            cabinet.microphones.push_back({row.at("id").get<std::uint64_t>(),
                                           slot_from_json(row.at("microphone")),
                                           slot_from_json(row.at("strip"))});
        }
        return cabinet;
    }

    /// @brief Writes a stage at rest.
    json resting_stage_to_json(const RestingStage& stage)
    {
        json object = {{"stage", K_STAGE_WORDS[static_cast<std::size_t>(stage.address.kind)]},
                       {"lane", stage.address.lane},
                       {"gear", json::array()}};
        for (const SlotSnapshot& gear : stage.gear)
        {
            json row;
            write_slot(gear, row);
            object["gear"].push_back(row);
        }
        if (stage.cabinet.has_value())
        {
            object["cabinet"] = resting_cabinet_to_json(*stage.cabinet);
        }
        return object;
    }

    /// @brief Reads what resting_stage_to_json() wrote.
    /// @param address The stage the object names.
    RestingStage resting_stage_from_json(const json& object, const StageAddress& address)
    {
        RestingStage stage;
        stage.address = address;
        for (const json& gear : object.value("gear", json::array()))
        {
            stage.gear.push_back(slot_from_json(gear));
        }
        if (object.contains("cabinet"))
        {
            stage.cabinet = resting_cabinet_from_json(object.at("cabinet"));
        }
        return stage;
    }

    /// @brief Reads the shape of a preset from format 3 on.
    RigShape read_stages(const json& object, const SlotByPresetId& slots)
    {
        RigShape shape;
        shape.topology.set_chain_type(word_at<ChainType>(object, "chain_type", K_CHAIN_WORDS));
        shape.topology.set_di_tap(word_at<DiTap>(object, "di_tap", K_TAP_WORDS));
        std::size_t dropped = 0;
        for (const json& row : object.value("stages", json::array()))
        {
            const std::vector<SlotId> gear = slots_at(row, "slots", slots);
            const std::optional<StageAddress> address = stage_at(row);
            if (!address.has_value())
            {
                dropped += gear.size();
                continue;
            }
            for (const SlotId slot : gear)
            {
                const std::size_t end = shape.topology.stage(*address).size();
                dropped += shape.topology.insert(*address, end, slot) ? 0u : 1u;
            }
        }
        warn_dropped(dropped);

        const std::vector<std::size_t> rooms =
            object.value("cabinet_rooms", std::vector<std::size_t>{});
        // A room opens only after the one numbered before it, so the lanes go in room by room.
        for (std::size_t room = 0; room < RigTopology::K_MAX_LANES; ++room)
        {
            for (std::size_t lane = 0; lane < rooms.size(); ++lane)
            {
                if (rooms[lane] == room)
                {
                    shape.topology.set_cabinet_room(lane, room);
                }
            }
        }

        const json mixer = object.value("mixer", json::object());
        read_mixer(mixer, slots, shape.hidden);
        shape.hidden.cabinet_bus = slot_at(mixer, "cabinet_bus", slots);
        shape.hidden.cabinet_bus_feeders = slots_at(mixer, "cabinet_bus_feeders", slots);
        const json strips = mixer.value("cabinet_strips", json::array());
        for (std::size_t lane = 0; lane < std::min(strips.size(), RigTopology::K_MAX_LANES); ++lane)
        {
            shape.hidden.cabinet_strips[lane] = slot_of(strips.at(lane), slots);
        }
        for (const json& room : object.value("rooms", json::array()))
        {
            shape.hidden.rooms.push_back(room_from_json(room, slots));
        }
        for (const json& stage : object.value("resting", json::array()))
        {
            if (const std::optional<StageAddress> address = stage_at(stage))
            {
                shape.resting.push_back(resting_stage_from_json(stage, *address));
            }
        }
        return shape;
    }

    /// @brief Reads a format 2 shape: its paths by the kind of each slot, its effects after the
    /// mixer as the master's, and its one room.
    RigShape read_branches(const json& object, const SlotByPresetId& slots,
                           const std::function<GearKind(SlotId)>& kind_of)
    {
        RigShape shape;
        shape.topology.set_chain_type(word_at<ChainType>(object, "chain_type", K_CHAIN_WORDS));
        std::size_t dropped = 0;
        const json branches = object.value("branches", json::array());
        for (std::size_t path = 0; path < branches.size(); ++path)
        {
            const json wrapped = {{"slots", branches.at(path)}};
            for (const SlotId slot : slots_at(wrapped, "slots", slots))
            {
                dropped += shape.topology.append(path, slot, kind_of(slot)) ? 0u : 1u;
            }
        }
        const std::vector<SlotId> post = slots_at(object, "post", slots);
        for (std::size_t index = 0; index < post.size(); ++index)
        {
            const bool placed =
                shape.topology.insert({StageKind::Master, 0}, index, post[index]);
            dropped += placed ? 0u : 1u;
        }
        warn_dropped(dropped);

        const json hidden = object.value("hidden", json::object());
        read_mixer(hidden, slots, shape.hidden);
        shape.hidden.rooms.push_back(room_from_json(hidden, slots));
        // The chain's join fed the amp bus where the cabinet bus now does.
        shape.hidden.cabinet_bus = slot_at(hidden, "join", slots);
        const std::optional<SlotId>& direct = shape.hidden.di_strip;
        std::vector<SlotId>& feeders = shape.hidden.amp_bus_feeders;
        if (object.value("di", false) && direct.has_value() &&
            std::find(feeders.begin(), feeders.end(), *direct) == feeders.end())
        {
            feeders.push_back(*direct);
            SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                        "the preset joined its direct path after the master effects; it now joins "
                        "at the mixer, in front of them");
        }
        return shape;
    }
} // namespace

nlohmann::json rig_shape_to_json(const RigShape& shape, const PresetIdBySlot& ids)
{
    const RigTopology& topology = shape.topology;
    json object;
    object["chain_type"] = K_CHAIN_WORDS[static_cast<std::size_t>(topology.chain_type())];
    object["di_tap"] = K_TAP_WORDS[static_cast<std::size_t>(topology.di_tap())];
    object["cabinet_rooms"] = json::array();
    for (std::size_t lane = 0; lane < RigTopology::K_MAX_LANES; ++lane)
    {
        object["cabinet_rooms"].push_back(topology.cabinet_room(lane));
    }
    object["stages"] = json::array();
    for (const StageAddress& address : topology.stages())
    {
        if (!topology.stage(address).empty())
        {
            object["stages"].push_back(
                {{"stage", K_STAGE_WORDS[static_cast<std::size_t>(address.kind)]},
                 {"lane", address.lane},
                 {"slots", slots_to_json(topology.stage(address), ids)}});
        }
    }

    const HiddenSlots& hidden = shape.hidden;
    json mixer;
    mixer["cabinet_strips"] = json::array();
    for (const std::optional<SlotId>& strip : hidden.cabinet_strips)
    {
        mixer["cabinet_strips"].push_back(slot_to_json(strip, ids));
    }
    mixer["cabinet_bus"] = slot_to_json(hidden.cabinet_bus, ids);
    mixer["cabinet_bus_feeders"] = slots_to_json(hidden.cabinet_bus_feeders, ids);
    mixer["di_strip"] = slot_to_json(hidden.di_strip, ids);
    mixer["amp_bus"] = slot_to_json(hidden.amp_bus, ids);
    mixer["amp_bus_feeders"] = slots_to_json(hidden.amp_bus_feeders, ids);
    mixer["master_strip"] = slot_to_json(hidden.master_strip, ids);
    object["mixer"] = mixer;
    object["rooms"] = json::array();
    for (const RoomSlots& room : hidden.rooms)
    {
        object["rooms"].push_back(room_to_json(room, ids));
    }
    for (const RestingStage& stage : shape.resting)
    {
        object["resting"].push_back(resting_stage_to_json(stage));
    }
    return object;
}

RigShape rig_shape_from_json(const nlohmann::json& json, int format, const SlotByPresetId& slots,
                             const std::function<GearKind(ui::SlotId)>& kind_of)
{
    return format == 2 ? read_branches(json, slots, kind_of) : read_stages(json, slots);
}
