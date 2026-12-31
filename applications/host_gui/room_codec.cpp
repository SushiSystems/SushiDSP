/**************************************************************************/
/* room_codec.cpp                                                         */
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
 * @file room_codec.cpp
 * @brief Implements the JSON form of a room: its shell, its poses, its cabinets and microphones.
 * @author Mustafa Garip & Sushi Systems
 */

#include "room_codec.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>

#include <nlohmann/json.hpp>

#include <SushiDSP/nodes/microphone/polar_pattern.hpp>
#include <SushiDSP/nodes/room/cabinet_geometry.hpp>
#include <SushiDSP/nodes/room/furniture.hpp>
#include <SushiDSP/nodes/room/materials.hpp>
#include <SushiDSP/nodes/room/microphone_model.hpp>
#include <SushiDSP/nodes/room/starter_scene.hpp>

namespace
{
    /// @brief Pairs one enumerator with the word a preset writes for it.
    template <typename Enum> struct Word
    {
            Enum value;
            const char* text;
    };

    /// @brief Names each scattering word as a preset writes it.
    constexpr Word<SushiDSP::room::Scattering> K_SCATTERING_WORDS[] = {
        {SushiDSP::room::Scattering::Flat, "flat"},
        {SushiDSP::room::Scattering::Textured, "textured"},
        {SushiDSP::room::Scattering::Cluttered, "cluttered"},
    };

    /// @brief Names each face as a preset writes it.
    constexpr Word<SushiDSP::room::Surface> K_SURFACE_WORDS[] = {
        {SushiDSP::room::Surface::MinusX, "minus_x"}, {SushiDSP::room::Surface::PlusX, "plus_x"},
        {SushiDSP::room::Surface::MinusY, "minus_y"}, {SushiDSP::room::Surface::PlusY, "plus_y"},
        {SushiDSP::room::Surface::Floor, "floor"},    {SushiDSP::room::Surface::Ceiling, "ceiling"},
    };

    /// @brief Writes the measures of a box.
    nlohmann::json box_to_json(const SushiDSP::room::CabinetGeometry& box)
    {
        return {{"columns", box.driver_columns},
                {"rows", box.driver_rows},
                {"driver_spacing_m", box.driver_spacing_m},
                {"cone_radius_m", box.cone_radius_m},
                {"breakup_frequency_hz", box.breakup_frequency_hz},
                {"width_m", box.baffle_width_m},
                {"height_m", box.height_m},
                {"depth_m", box.depth_m},
                {"back_opening", box.back_opening}};
    }

    /// @brief Reads the measures of a box.
    /// @throws std::runtime_error for a box no cabinet can have.
    SushiDSP::room::CabinetGeometry box_from_json(const nlohmann::json& object)
    {
        SushiDSP::room::CabinetGeometry box = SushiDSP::room::K_CABINET4X12;
        box.driver_columns = object.value("columns", box.driver_columns);
        box.driver_rows = object.value("rows", box.driver_rows);
        box.driver_spacing_m = object.value("driver_spacing_m", box.driver_spacing_m);
        box.cone_radius_m = object.value("cone_radius_m", box.cone_radius_m);
        box.breakup_frequency_hz = object.value("breakup_frequency_hz", box.breakup_frequency_hz);
        box.baffle_width_m = object.value("width_m", box.baffle_width_m);
        box.height_m = object.value("height_m", box.height_m);
        box.depth_m = object.value("depth_m", box.depth_m);
        box.back_opening = object.value("back_opening", box.back_opening);
        const auto is_length = [](double metres)
        {
            constexpr double K_LONGEST_M = 2.0;
            return metres > 0.0 && metres <= K_LONGEST_M;
        };
        const bool counts = box.driver_columns >= 1u && box.driver_columns <= 2u &&
                            box.driver_rows >= 1u && box.driver_rows <= 2u;
        const bool lengths = is_length(box.cone_radius_m) && is_length(box.baffle_width_m) &&
                             is_length(box.height_m) && is_length(box.depth_m) &&
                             (box.driver_spacing_m == 0.0 || is_length(box.driver_spacing_m));
        const bool rest =
            box.breakup_frequency_hz > 0.0 && box.back_opening >= 0.0 && box.back_opening <= 1.0;
        if (!counts || !lengths || !rest)
        {
            throw std::runtime_error("RigController: a preset's room holds a box of impossible "
                                     "measures");
        }
        return box;
    }

    /// @brief Returns the word of an enumerator.
    /// @throws std::runtime_error for a value no row names.
    template <typename Enum, std::size_t N>
    std::string word_of(const Word<Enum> (&words)[N], Enum value)
    {
        for (const Word<Enum>& row : words)
        {
            if (row.value == value)
            {
                return row.text;
            }
        }
        throw std::runtime_error("RigController: a room field holds a value no preset word names");
    }

    /// @brief Returns the enumerator of a word.
    /// @throws std::runtime_error for a word no row carries.
    template <typename Enum, std::size_t N>
    Enum value_of(const Word<Enum> (&words)[N], const std::string& text, const char* field)
    {
        for (const Word<Enum>& row : words)
        {
            if (text == row.text)
            {
                return row.value;
            }
        }
        throw std::runtime_error(std::string("RigController: unknown ") + field + " '" + text +
                                 "' in a preset's room");
    }

    /// @brief Returns the preset word of a material, read from the absorption table.
    /// @throws std::runtime_error for a value no table row names.
    std::string material_word(SushiDSP::room::MaterialId id)
    {
        if (static_cast<std::size_t>(id) >= SushiDSP::room::K_MATERIAL_COUNT)
        {
            throw std::runtime_error(
                "RigController: a room field holds a value no preset word names");
        }
        return SushiDSP::room::material(id).key;
    }

    /// @brief Returns the material a preset word names, read from the absorption table.
    /// @throws std::runtime_error for a word no table row carries.
    SushiDSP::room::MaterialId material_from_word(const std::string& text, const char* field)
    {
        SushiDSP::room::MaterialId id{};
        if (!SushiDSP::room::find_material(text.c_str(), id))
        {
            throw std::runtime_error(std::string("RigController: unknown ") + field + " '" + text +
                                     "' in a preset's room");
        }
        return id;
    }

    /// @brief Returns the preset word of a furnishing, read from the furniture table.
    /// @throws std::runtime_error for a value no table row names.
    std::string furniture_word(SushiDSP::room::FurnitureId id)
    {
        if (static_cast<std::size_t>(id) >= SushiDSP::room::K_FURNITURE_COUNT)
        {
            throw std::runtime_error(
                "RigController: a room field holds a value no preset word names");
        }
        return SushiDSP::room::furniture(id).key;
    }

    /// @brief Returns the furnishing a preset word names, read from the furniture table.
    /// @throws std::runtime_error for a word no table row carries.
    SushiDSP::room::FurnitureId furniture_from_word(const std::string& text, const char* field)
    {
        SushiDSP::room::FurnitureId id{};
        if (!SushiDSP::room::find_furniture(text.c_str(), id))
        {
            throw std::runtime_error(std::string("RigController: unknown ") + field + " '" + text +
                                     "' in a preset's room");
        }
        return id;
    }

    /// @brief Returns the polar pattern a microphone's row names.
    /// @throws std::runtime_error for a word no pattern carries.
    SushiDSP::PolarPattern pattern_of(const nlohmann::json& row)
    {
        const std::string text = row.at("pattern").get<std::string>();
        const std::optional<SushiDSP::PolarPattern> pattern = SushiDSP::find_polar_pattern(text);
        if (!pattern)
        {
            throw std::runtime_error("RigController: unknown pattern '" + text +
                                     "' in a preset's room");
        }
        return *pattern;
    }

    /// @brief Writes a point as a three-number array.
    nlohmann::json vec3_to_json(const SushiDSP::room::Vec3& point)
    {
        return nlohmann::json::array({point.x, point.y, point.z});
    }

    /// @brief Reads a three-number array as a point.
    /// @throws std::runtime_error when the array does not hold three numbers.
    SushiDSP::room::Vec3 vec3_from_json(const nlohmann::json& array, const char* field)
    {
        if (!array.is_array() || array.size() != 3)
        {
            throw std::runtime_error(std::string("RigController: a preset's room ") + field +
                                     " is not three numbers");
        }
        return SushiDSP::room::Vec3{array.at(0).get<double>(), array.at(1).get<double>(),
                                    array.at(2).get<double>()};
    }

    /// @brief Writes a pose as its position and its yaw.
    nlohmann::json pose_to_json(const SushiDSP::room::Vec3& position, double yaw_rad)
    {
        nlohmann::json pose = nlohmann::json::object();
        pose["position"] = vec3_to_json(position);
        pose["yaw_rad"] = yaw_rad;
        return pose;
    }

    /// @brief Reads a pose written by pose_to_json into a position and a yaw, leaving either
    /// as it was when the preset omits it.
    void pose_from_json(const nlohmann::json& pose, const char* field,
                        SushiDSP::room::Vec3& position, double& yaw_rad)
    {
        if (pose.contains("position"))
        {
            position = vec3_from_json(pose.at("position"), field);
        }
        yaw_rad = pose.value("yaw_rad", yaw_rad);
    }
} // namespace

nlohmann::json room_scene_to_json(const SushiDSP::room::RoomScene& scene)
{
    nlohmann::json room = nlohmann::json::object();
    room["dimensions"] = vec3_to_json(scene.dimensions);

    nlohmann::json surfaces = nlohmann::json::array();
    nlohmann::json scattering = nlohmann::json::array();
    for (std::size_t face = 0; face < SushiDSP::room::K_SURFACE_COUNT; ++face)
    {
        surfaces.push_back(material_word(scene.surfaces[face]));
        scattering.push_back(word_of(K_SCATTERING_WORDS, scene.scattering[face]));
    }
    room["surfaces"] = surfaces;
    room["scattering"] = scattering;

    nlohmann::json patches = nlohmann::json::array();
    for (std::uint32_t index = 0; index < scene.patch_count; ++index)
    {
        const SushiDSP::room::RoomScene::Patch& patch = scene.patches[index];
        nlohmann::json row = nlohmann::json::object();
        row["surface"] = word_of(K_SURFACE_WORDS, patch.surface);
        row["material"] = material_word(patch.material);
        row["area_m2"] = patch.area_m2;
        patches.push_back(row);
    }
    room["patches"] = patches;

    if (scene.furnishing_count > 0)
    {
        nlohmann::json furnishings = nlohmann::json::array();
        const std::uint32_t live = std::min<std::uint32_t>(
            scene.furnishing_count,
            static_cast<std::uint32_t>(SushiDSP::room::RoomScene::K_MAX_FURNISHINGS));
        for (std::uint32_t index = 0; index < live; ++index)
        {
            const SushiDSP::room::RoomScene::Furnishing& entry = scene.furnishings[index];
            nlohmann::json row = nlohmann::json::object();
            row["item"] = furniture_word(entry.item);
            row["quantity"] = entry.quantity;
            if (entry.placed)
            {
                row["position"] = nlohmann::json::array({entry.x_m, entry.y_m});
                row["yaw"] = entry.yaw_rad;
            }
            furnishings.push_back(row);
        }
        room["furnishings"] = furnishings;
    }
    room["built_room_loss"] = scene.built_room_loss;

    room["source"] = pose_to_json(scene.source_position, scene.source_yaw_rad);
    room["listener"] = pose_to_json(scene.listener_position, scene.listener_yaw_rad);
    nlohmann::json microphone =
        pose_to_json(scene.microphone_position, scene.microphone_yaw_rad);
    microphone["pattern"] = SushiDSP::polar_pattern_figures(scene.microphone_pattern).key;
    room["microphone"] = microphone;

    nlohmann::json cabinet = nlohmann::json::object();
    cabinet["cone_radius_m"] = scene.cabinet.cone_radius_m;
    cabinet["driver_spacing_m"] = scene.cabinet.driver_spacing_m;
    cabinet["baffle_width_m"] = scene.cabinet.baffle_width_m;
    cabinet["breakup_frequency_hz"] = scene.cabinet.breakup_frequency_hz;
    room["cabinet"] = cabinet;
    return room;
}

SushiDSP::room::RoomScene room_scene_from_json(const nlohmann::json& room)
{
    SushiDSP::room::RoomScene scene = SushiDSP::room::starter_scene();
    if (room.contains("dimensions"))
    {
        scene.dimensions = vec3_from_json(room.at("dimensions"), "dimensions");
    }
    if (room.contains("surfaces"))
    {
        const nlohmann::json& surfaces = room.at("surfaces");
        for (std::size_t face = 0;
             face < surfaces.size() && face < SushiDSP::room::K_SURFACE_COUNT; ++face)
        {
            scene.surfaces[face] =
                material_from_word(surfaces.at(face).get<std::string>(), "material");
        }
    }
    if (room.contains("scattering"))
    {
        const nlohmann::json& scattering = room.at("scattering");
        for (std::size_t face = 0;
             face < scattering.size() && face < SushiDSP::room::K_SURFACE_COUNT; ++face)
        {
            scene.scattering[face] = value_of(
                K_SCATTERING_WORDS, scattering.at(face).get<std::string>(), "scattering");
        }
    }
    if (room.contains("patches"))
    {
        scene.patch_count = 0;
        for (const nlohmann::json& row : room.at("patches"))
        {
            if (scene.patch_count >= SushiDSP::room::RoomScene::K_MAX_PATCHES)
            {
                throw std::runtime_error(
                    "RigController: a preset's room carries more than " +
                    std::to_string(SushiDSP::room::RoomScene::K_MAX_PATCHES) + " patches");
            }
            SushiDSP::room::RoomScene::Patch& patch = scene.patches[scene.patch_count++];
            patch.surface =
                value_of(K_SURFACE_WORDS, row.at("surface").get<std::string>(), "surface");
            patch.material =
                material_from_word(row.at("material").get<std::string>(), "material");
            patch.area_m2 = row.at("area_m2").get<double>();
        }
    }
    if (room.contains("furnishings"))
    {
        const nlohmann::json& furnishings = room.at("furnishings");
        if (!furnishings.is_array())
        {
            throw std::runtime_error(
                "RigController: a preset's room holds furnishings that are not an array");
        }
        scene.furnishing_count = 0;
        for (const nlohmann::json& row : furnishings)
        {
            if (scene.furnishing_count >= SushiDSP::room::RoomScene::K_MAX_FURNISHINGS)
            {
                throw std::runtime_error(
                    "RigController: a preset's room carries more than " +
                    std::to_string(SushiDSP::room::RoomScene::K_MAX_FURNISHINGS) +
                    " furnishings");
            }
            const nlohmann::json& quantity = row.at("quantity");
            if (!quantity.is_number())
            {
                throw std::runtime_error(
                    "RigController: a preset's furnishing quantity is not a number");
            }
            SushiDSP::room::RoomScene::Furnishing& entry =
                scene.furnishings[scene.furnishing_count++];
            entry.item = furniture_from_word(row.at("item").get<std::string>(), "furnishing");
            entry.quantity = quantity.get<double>();
            entry.placed = false;
            entry.x_m = 0.0;
            entry.y_m = 0.0;
            entry.yaw_rad = 0.0;
            if (row.contains("position"))
            {
                const nlohmann::json& position = row.at("position");
                if (!position.is_array() || position.size() != 2 ||
                    !position[0].is_number() || !position[1].is_number())
                {
                    throw std::runtime_error(
                        "RigController: a preset's furnishing position is not two numbers");
                }
                entry.placed = true;
                entry.x_m = position[0].get<double>();
                entry.y_m = position[1].get<double>();
                entry.yaw_rad = row.value("yaw", 0.0);
            }
        }
    }
    else
    {
        scene.furnishing_count = 0;
    }
    scene.built_room_loss = false;
    if (room.contains("built_room_loss"))
    {
        const nlohmann::json& loss = room.at("built_room_loss");
        if (!loss.is_boolean())
        {
            throw std::runtime_error(
                "RigController: a preset's room holds a built_room_loss that is not a boolean");
        }
        scene.built_room_loss = loss.get<bool>();
    }
    if (room.contains("source"))
    {
        pose_from_json(room.at("source"), "source", scene.source_position,
                       scene.source_yaw_rad);
    }
    if (room.contains("listener"))
    {
        pose_from_json(room.at("listener"), "listener", scene.listener_position,
                       scene.listener_yaw_rad);
    }
    if (room.contains("microphone"))
    {
        const nlohmann::json& microphone = room.at("microphone");
        pose_from_json(microphone, "microphone", scene.microphone_position,
                       scene.microphone_yaw_rad);
        if (microphone.contains("pattern"))
        {
            scene.microphone_pattern = pattern_of(microphone);
        }
    }
    if (room.contains("cabinet"))
    {
        const nlohmann::json& cabinet = room.at("cabinet");
        scene.cabinet.cone_radius_m =
            cabinet.value("cone_radius_m", scene.cabinet.cone_radius_m);
        scene.cabinet.driver_spacing_m =
            cabinet.value("driver_spacing_m", scene.cabinet.driver_spacing_m);
        scene.cabinet.baffle_width_m =
            cabinet.value("baffle_width_m", scene.cabinet.baffle_width_m);
        scene.cabinet.breakup_frequency_hz =
            cabinet.value("breakup_frequency_hz", scene.cabinet.breakup_frequency_hz);
    }
    return scene;
}

SushiDSP::room::RoomScene scene_of(const SushiDSP::Room::Arrangement& arrangement)
{
    SushiDSP::room::RoomScene scene = arrangement.shell();
    scene.listener_position = arrangement.listener().position;
    scene.listener_yaw_rad = arrangement.listener().yaw_rad;
    if (!arrangement.sources().empty())
    {
        scene.source_position = arrangement.sources().front().pose.position;
        scene.source_yaw_rad = arrangement.sources().front().pose.yaw_rad;
    }
    return scene;
}

nlohmann::json arrangement_to_json(const SushiDSP::Room::Arrangement& arrangement,
                                   const PresetIdBySlot& ids)
{
    nlohmann::json room = room_scene_to_json(scene_of(arrangement));

    const auto name_node = [&ids](nlohmann::json& row, std::uint64_t id)
    {
        row["id"] = id;
        const auto found = ids.find(static_cast<ui::SlotId>(id));
        if (id <= 0xFFFFFFFFu && found != ids.end())
        {
            row["node"] = found->second;
        }
    };
    nlohmann::json sources = nlohmann::json::array();
    for (const SushiDSP::Room::SourcePlacement& source : arrangement.sources())
    {
        nlohmann::json row = pose_to_json(source.pose.position, source.pose.yaw_rad);
        name_node(row, source.id);
        SushiDSP::room::CabinetKind kind{};
        if (SushiDSP::room::cabinet_kind_of(source.cabinet, kind))
        {
            row["cabinet"] = SushiDSP::room::cabinet_preset(kind).key;
        }
        else
        {
            row["box"] = box_to_json(source.cabinet);
        }
        sources.push_back(row);
    }
    room["sources"] = sources;

    nlohmann::json microphones = nlohmann::json::array();
    for (const SushiDSP::Room::MicrophonePlacement& microphone : arrangement.microphones())
    {
        nlohmann::json row = pose_to_json(microphone.pose.position, microphone.pose.yaw_rad);
        row["pattern"] = SushiDSP::polar_pattern_figures(microphone.pattern).key;
        row["proximity"] = microphone.proximity;
        row["model"] = SushiDSP::room::microphone_preset(microphone.kind).key;
        name_node(row, microphone.id);
        microphones.push_back(row);
    }
    room["microphones"] = microphones;
    return room;
}

SushiDSP::Room::Arrangement arrangement_from_json(const nlohmann::json& room,
                                                  const SlotByPresetId& slots)
{
    const SushiDSP::room::RoomScene scene = room_scene_from_json(room);
    SushiDSP::Room::Arrangement arrangement;
    arrangement.set_shell(scene);
    arrangement.set_listener({scene.listener_position, scene.listener_yaw_rad});

    const auto identity = [&slots](const nlohmann::json& row, std::size_t index)
    {
        if (row.contains("node") && row.at("node").is_number_integer())
        {
            const auto found = slots.find(row.at("node").get<int>());
            if (found != slots.end())
            {
                return static_cast<std::uint64_t>(found->second);
            }
        }
        return row.value("id", static_cast<std::uint64_t>(index));
    };
    std::string reason;
    std::size_t index = 0;
    for (const nlohmann::json& row : room.value("sources", nlohmann::json::array()))
    {
        SushiDSP::Room::SourcePlacement source;
        source.pose = {scene.source_position, scene.source_yaw_rad};
        pose_from_json(row, "source", source.pose.position, source.pose.yaw_rad);
        source.id = identity(row, index++);
        source.cabinet = scene.cabinet;
        if (row.contains("cabinet"))
        {
            SushiDSP::room::CabinetKind kind{};
            const std::string word = row.at("cabinet").get<std::string>();
            if (!SushiDSP::room::find_cabinet(word.c_str(), kind))
            {
                throw std::runtime_error("RigController: unknown cabinet '" + word +
                                         "' in a preset's room");
            }
            source.cabinet = SushiDSP::room::cabinet_preset(kind).geometry;
        }
        else if (row.contains("box"))
        {
            source.cabinet = box_from_json(row.at("box"));
        }
        if (!arrangement.add_source(source, reason))
        {
            throw std::runtime_error("RigController: a preset's room: " + reason);
        }
    }
    index = 0;
    for (const nlohmann::json& row : room.value("microphones", nlohmann::json::array()))
    {
        SushiDSP::Room::MicrophonePlacement microphone;
        microphone.pose = {scene.microphone_position, scene.microphone_yaw_rad};
        pose_from_json(row, "microphone", microphone.pose.position, microphone.pose.yaw_rad);
        if (row.contains("pattern"))
        {
            microphone.pattern = pattern_of(row);
        }
        microphone.proximity = row.value("proximity", true);
        if (row.contains("model"))
        {
            const std::string word = row.at("model").get<std::string>();
            if (!SushiDSP::room::find_microphone(word.c_str(), microphone.kind))
            {
                throw std::runtime_error("RigController: unknown microphone '" + word +
                                         "' in a preset's room");
            }
        }
        microphone.id = identity(row, index++);
        if (!arrangement.add_microphone(microphone, reason))
        {
            throw std::runtime_error("RigController: a preset's room: " + reason);
        }
    }
    return arrangement;
}
