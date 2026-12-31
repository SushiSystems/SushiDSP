/**************************************************************************/
/* room_inspector.cpp                                                     */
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
 * @file room_inspector.cpp
 * @brief Implements the pane that edits a room and what stands in it.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/room_inspector.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <functional>

#include <imgui.h>

#include <SushiDSP/nodes/microphone/polar_pattern.hpp>
#include <SushiDSP/nodes/room/furniture.hpp>
#include <SushiDSP/nodes/room/materials.hpp>
#include <SushiDSP/nodes/room/microphone_model.hpp>
#include <SushiDSP/nodes/room/modal_solver.hpp>
#include <SushiDSP/nodes/room/room_node.hpp>

#include "ui/furnishing_list.hpp"
#include "ui/patch_list.hpp"
#include "ui/scene_solids.hpp"
#include "ui/studio_plan.hpp"
#include "ui/theme.hpp"

namespace ui
{
    namespace
    {
        using SushiDSP::room::RoomScene;

        /// @brief Names the faces in Surface order.
        constexpr const char* K_SURFACES[SushiDSP::room::K_SURFACE_COUNT] = {
            "Left wall", "Right wall", "Front wall", "Back wall", "Floor", "Ceiling"};

        /// @brief Lists the scattering words, in Scattering order.
        constexpr const char* K_SCATTERING = "Flat\0Textured\0Cluttered\0";

        /// @brief Lists the direct sound's arrival, in the room parameter's order.
        constexpr const char* K_ARRIVALS = "At once\0After its flight\0";

        /// @brief Returns a list of names as ImGui's combo takes them.
        std::string joined(std::size_t count, const std::function<const char*(std::size_t)>& name)
        {
            std::string names;
            for (std::size_t index = 0; index < count; ++index)
            {
                names += name(index);
                names.push_back('\0');
            }
            return names;
        }

        /// @brief Returns the names of the faces, the patterns, the materials or the furniture for
        /// a combo.
        const std::string& surface_names()
        {
            static const std::string K_NAMES = joined(SushiDSP::room::K_SURFACE_COUNT,
                                                      [](std::size_t index)
                                                      {
                                                          return K_SURFACES[index];
                                                      });
            return K_NAMES;
        }

        /// @copydoc surface_names
        const std::string& pattern_names()
        {
            static const std::string K_NAMES =
                joined(SushiDSP::K_POLAR_PATTERN_COUNT,
                       [](std::size_t index)
                       {
                           return SushiDSP::polar_pattern_names()[index];
                       });
            return K_NAMES;
        }

        /// @copydoc surface_names
        const std::string& material_names()
        {
            static const std::string K_NAMES = joined(
                SushiDSP::room::K_MATERIAL_COUNT,
                [](std::size_t index)
                {
                    return SushiDSP::room::material(static_cast<SushiDSP::room::MaterialId>(index))
                        .name;
                });
            return K_NAMES;
        }

        /// @copydoc surface_names
        const std::string& furniture_names()
        {
            static const std::string K_NAMES =
                joined(SushiDSP::room::K_FURNITURE_COUNT,
                       [](std::size_t index)
                       {
                           return SushiDSP::room::furniture(
                                      static_cast<SushiDSP::room::FurnitureId>(index))
                               .name;
                       });
            return K_NAMES;
        }

        /// @brief Writes a field's name in the left column and gives the field the right one.
        /// @param label The name; one that starts with ## is an id alone and is not written.
        /// @return The field's id.
        std::string name_field(const char* label)
        {
            if (label[0] == '#')
            {
                return label;
            }
            ImGui::AlignTextToFramePadding();
            ImGui::TextColored(to_imvec4(palette().dim), "%s", label);
            ImGui::SameLine(0.34f * ImGui::GetWindowWidth());
            ImGui::SetNextItemWidth(-1.0f);
            return std::string("##") + label;
        }

        /// @brief Draws a combo over an enumeration.
        template <typename Value> bool choose(const char* label, Value& value, const char* items)
        {
            int index = static_cast<int>(value);
            ImGui::SetNextItemWidth(-1.0f);
            if (!ImGui::Combo(name_field(label).c_str(), &index, items) ||
                index == static_cast<int>(value))
            {
                return false;
            }
            value = static_cast<Value>(index);
            return true;
        }

        /// @brief Draws a number that is dragged or typed.
        bool number(const char* label, double& value, float speed, double low, double high,
                    const char* format)
        {
            return ImGui::DragScalar(name_field(label).c_str(), ImGuiDataType_Double, &value, speed,
                                     &low, &high, format, ImGuiSliderFlags_AlwaysClamp);
        }

        /// @brief Draws a line of secondary text, wrapped.
        void note(const char* text)
        {
            ImGui::PushStyleColor(ImGuiCol_Text, to_imvec4(palette().dim));
            ImGui::TextWrapped("%s", text);
            ImGui::PopStyleColor();
        }

        /// @brief Draws a direction in degrees.
        bool turn(double& yaw_rad)
        {
            constexpr double K_DEGREES = 57.29577951308232;
            double angle = yaw_rad * K_DEGREES;
            if (!number("Facing", angle, 0.5f, -180.0, 180.0, "%.0f deg"))
            {
                return false;
            }
            yaw_rad = angle / K_DEGREES;
            return true;
        }

        /// @brief Draws a pose: where something stands and which way it faces.
        bool pose_fields(SushiDSP::Room::Pose& pose, const SushiDSP::room::Vec3& size)
        {
            bool changed = number("Across", pose.position.x, 0.01f, 0.0, size.x, "%.2f m");
            changed = number("Deep", pose.position.y, 0.01f, 0.0, size.y, "%.2f m") || changed;
            changed = number("Height", pose.position.z, 0.01f, 0.0, size.z, "%.2f m") || changed;
            return turn(pose.yaw_rad) || changed;
        }

        /// @brief Draws a microphone's place against the cone nearest to it.
        bool cone_fields(const SushiDSP::Room::Arrangement& arrangement, SushiDSP::Room::Pose& pose)
        {
            const std::optional<MicrophoneAim> aim = nearest_cone(arrangement, pose.position);
            if (!aim.has_value())
            {
                return false;
            }
            const auto& sources = arrangement.sources();
            std::size_t source = aim->source;
            std::uint32_t driver = aim->driver;
            double front = 100.0 * way_from_box(aim->in_front_m, sources[source].cabinet.depth_m);
            double aside = aim->aside_m * 100.0;
            double above = aim->above_m * 100.0;
            const auto label_of = [&sources](std::size_t cabinet, std::uint32_t cone)
            {
                return "Cabinet " + std::to_string(cabinet + 1) + ", " +
                       cone_label(sources[cabinet].cabinet, cone);
            };
            bool changed = false;
            if (ImGui::BeginCombo(name_field("Cone").c_str(), label_of(source, driver).c_str()))
            {
                for (std::size_t cabinet = 0; cabinet < sources.size(); ++cabinet)
                {
                    for (std::uint32_t cone = 0; cone < sources[cabinet].cabinet.driver_count();
                         ++cone)
                    {
                        const bool current = cabinet == source && cone == driver;
                        if (ImGui::Selectable(label_of(cabinet, cone).c_str(), current))
                        {
                            // A newly chosen cone is taken on its axis, at the distance held.
                            source = cabinet;
                            driver = cone;
                            front = std::clamp(front, 1.0, 100.0);
                            aside = 0.0;
                            above = 0.0;
                            changed = true;
                        }
                    }
                }
                ImGui::EndCombo();
            }
            changed = number("Distance", front, 0.1f, -500.0, 500.0,
                             front < 0.0 ? "%.1f cm, behind" : "%.1f cm") ||
                      changed;
            changed = number("Aside", aside, 0.1f, -200.0, 200.0, "%.1f cm") || changed;
            changed = number("Above", above, 0.1f, -200.0, 200.0, "%.1f cm") || changed;
            if (changed)
            {
                const double in_front =
                    way_from_baffle(front * 0.01, sources[source].cabinet.depth_m);
                pose = microphone_on_cone(sources[source].pose, sources[source].cabinet, driver,
                                          in_front, aside * 0.01, above * 0.01);
            }
            return changed;
        }

        /// @brief Draws the fields of one placed furnishing.
        bool furnishing_fields(SushiDSP::Room::Arrangement& arrangement,
                               std::optional<SceneItem>& selected)
        {
            RoomScene shell = arrangement.shell();
            const auto index = static_cast<std::uint32_t>(selected->id);
            if (index >= shell.furnishing_count || !shell.furnishings[index].placed)
            {
                selected.reset();
                return false;
            }
            RoomScene::Furnishing& entry = shell.furnishings[index];
            ImGui::SeparatorText("Furnishing");
            bool changed = choose("##item", entry.item, furniture_names().c_str());
            changed =
                number("Across", entry.x_m, 0.01f, 0.0, shell.dimensions.x, "%.2f m") || changed;
            changed =
                number("Deep", entry.y_m, 0.01f, 0.0, shell.dimensions.y, "%.2f m") || changed;
            changed = turn(entry.yaw_rad) || changed;
            note("It absorbs sound around the place it stands on.");
            if (ImGui::Button("Take it out of the room", ImVec2(-1.0f, 0.0f)))
            {
                remove_furnishing(shell, index);
                selected.reset();
                changed = true;
            }
            if (changed)
            {
                arrangement.set_shell(shell);
            }
            return changed;
        }

        /// @brief Draws the list of patches and the row that adds one.
        bool patch_fields(RoomScene& shell, int& added_surface, int& added_material)
        {
            bool changed = false;
            std::uint32_t removed = shell.patch_count;
            for (std::uint32_t index = 0; index < shell.patch_count; ++index)
            {
                ImGui::PushID(static_cast<int>(index));
                RoomScene::Patch& patch = shell.patches[index];
                changed = choose("##surface", patch.surface, surface_names().c_str()) || changed;
                changed = choose("##material", patch.material, material_names().c_str()) || changed;
                double area = patch.area_m2;
                if (number("##area", area, 0.05f, 0.05, shell.face_area_m2(patch.surface),
                           "%.2f m2"))
                {
                    changed = set_patch_area(shell, index, area) || changed;
                }
                ImGui::SameLine();
                if (ImGui::Button("Remove"))
                {
                    removed = index;
                }
                ImGui::Spacing();
                ImGui::PopID();
            }
            if (removed < shell.patch_count)
            {
                remove_patch(shell, removed);
                changed = true;
            }
            ImGui::SetNextItemWidth(-1.0f);
            ImGui::Combo("##new_surface", &added_surface, surface_names().c_str());
            ImGui::SetNextItemWidth(-1.0f);
            ImGui::Combo("##new_material", &added_material, material_names().c_str());
            ImGui::BeginDisabled(shell.patch_count >= RoomScene::K_MAX_PATCHES);
            if (ImGui::Button("Add this opening or covering", ImVec2(-1.0f, 0.0f)))
            {
                const auto surface = static_cast<SushiDSP::room::Surface>(added_surface);
                const double area =
                    std::min(default_patch_area(surface), 0.5 * shell.face_area_m2(surface));
                changed =
                    add_patch(shell, surface,
                              static_cast<SushiDSP::room::MaterialId>(added_material), area) ||
                    changed;
            }
            ImGui::EndDisabled();
            return changed;
        }

        /// @brief Draws the list of furnishings and the row that adds one.
        bool furnishing_list_fields(RoomScene& shell, int& added_item)
        {
            bool changed = false;
            std::uint32_t removed = shell.furnishing_count;
            for (std::uint32_t index = 0; index < shell.furnishing_count; ++index)
            {
                ImGui::PushID(static_cast<int>(index));
                RoomScene::Furnishing& entry = shell.furnishings[index];
                changed = choose("##item", entry.item, furniture_names().c_str()) || changed;
                double quantity = entry.quantity;
                if (number("##quantity", quantity, 0.1f, 0.1, 2000.0, "%.1f"))
                {
                    changed = set_furnishing_quantity(shell, index, quantity) || changed;
                }
                ImGui::SameLine();
                if (ImGui::Button("Remove"))
                {
                    removed = index;
                }
                bool placed = entry.placed;
                if (ImGui::Checkbox("Has a place of its own", &placed))
                {
                    changed = (placed ? place_furnishing(shell, index, 0.5 * shell.dimensions.x,
                                                         0.5 * shell.dimensions.y)
                                      : unplace_furnishing(shell, index)) ||
                              changed;
                }
                ImGui::Spacing();
                ImGui::PopID();
            }
            if (removed < shell.furnishing_count)
            {
                remove_furnishing(shell, removed);
                changed = true;
            }
            ImGui::SetNextItemWidth(-1.0f);
            ImGui::Combo("##new_item", &added_item, furniture_names().c_str());
            ImGui::BeginDisabled(shell.furnishing_count >= RoomScene::K_MAX_FURNISHINGS);
            if (ImGui::Button("Add to the room", ImVec2(-1.0f, 0.0f)))
            {
                const auto item = static_cast<SushiDSP::room::FurnitureId>(added_item);
                if (add_furnishing(shell, item, default_furnishing_quantity(item)))
                {
                    place_furnishing(shell, shell.furnishing_count - 1u, 0.5 * shell.dimensions.x,
                                     0.5 * shell.dimensions.y);
                    changed = true;
                }
            }
            ImGui::EndDisabled();
            return changed;
        }

        /// @brief Draws what the room node computed for the room in place.
        void readouts(const SushiDSP::room::RoomHost* host, const RoomScene& shell)
        {
            if (host == nullptr)
            {
                note("Not computed, because nothing of this room is heard. Switch its listener on "
                     "in the mixer, or add a microphone, to hear it.");
                return;
            }
            const double schroeder = host->schroeder_frequency_hz();
            const double modes =
                std::max(0.0, SushiDSP::room::ModalSolver::estimated_count(shell, schroeder));
            char text[160];
            std::snprintf(text, sizeof(text),
                          "%.0f m3. Separate modes up to %.0f Hz, about %.0f of them.",
                          shell.volume_m3(), schroeder, modes);
            note(text);
            if (host->hrtf_source() != SushiDSP::room::HrtfSource::Measured)
            {
                note("The listener has no measured ears: front and back sound alike.");
            }
        }
    } // namespace

    bool RoomInspector::draw_microphone(SlotSettings& slots, Arrangement& arrangement,
                                        const SceneItem& selected)
    {
        SushiDSP::Room::MicrophonePlacement microphone = *arrangement.find_microphone(selected.id);
        const auto slot = static_cast<SlotId>(selected.id);
        ImGui::SeparatorText("Microphone");
        bool changed = false;
        if (choose("Pattern", microphone.pattern, pattern_names().c_str()))
        {
            slots.set_parameter(slot, "pattern", static_cast<float>(microphone.pattern));
            changed = true;
        }
        if (ImGui::Checkbox("Proximity effect", &microphone.proximity))
        {
            slots.set_parameter(slot, "proximity", microphone.proximity ? 1.0f : 0.0f);
            changed = true;
        }
        ImGui::SeparatorText("Against a cone");
        changed = cone_fields(arrangement, microphone.pose) || changed;
        ImGui::SeparatorText("In the room");
        changed = pose_fields(microphone.pose, arrangement.shell().dimensions) || changed;
        if (changed)
        {
            arrangement.update_microphone(microphone);
        }
        return changed;
    }

    bool RoomInspector::draw_item(const Surroundings& around, Arrangement& arrangement,
                                  std::optional<SceneItem>& selected)
    {
        const SushiDSP::room::Vec3 size = arrangement.shell().dimensions;
        switch (selected->kind)
        {
        case SceneItemKind::Cabinet:
        {
            const SushiDSP::Room::SourcePlacement* held = arrangement.find_source(selected->id);
            if (held == nullptr)
            {
                break;
            }
            ImGui::SeparatorText("Cabinet");
            SushiDSP::Room::Pose pose = held->pose;
            return pose_fields(pose, size) && arrangement.move_source(selected->id, pose);
        }
        case SceneItemKind::Microphone:
            if (arrangement.find_microphone(selected->id) == nullptr)
            {
                break;
            }
            return draw_microphone(around.slots, arrangement, *selected);
        case SceneItemKind::Listener:
        {
            ImGui::SeparatorText("Listener");
            SushiDSP::Room::Pose pose = arrangement.listener();
            const bool changed = pose_fields(pose, size);
            arrangement.set_listener(pose);
            return changed;
        }
        case SceneItemKind::Furnishing:
            return furnishing_fields(arrangement, selected);
        }
        selected.reset();
        return false;
    }

    bool RoomInspector::draw_room(Arrangement& arrangement)
    {
        RoomScene shell = arrangement.shell();
        const double low = RoomScene::K_MIN_DIMENSION;
        const double high = RoomScene::K_MAX_DIMENSION;
        ImGui::SeparatorText("Room");
        bool changed = number("Length", shell.dimensions.x, 0.02f, low, high, "%.2f m");
        changed = number("Depth", shell.dimensions.y, 0.02f, low, high, "%.2f m") || changed;
        changed = number("Ceiling", shell.dimensions.z, 0.02f, low, high, "%.2f m") || changed;
        if (ImGui::CollapsingHeader("Surfaces"))
        {
            for (std::size_t face = 0; face < SushiDSP::room::K_SURFACE_COUNT; ++face)
            {
                ImGui::PushID(static_cast<int>(face));
                ImGui::TextUnformatted(K_SURFACES[face]);
                changed =
                    choose("##material", shell.surfaces[face], material_names().c_str()) || changed;
                changed = choose("##scattering", shell.scattering[face], K_SCATTERING) || changed;
                ImGui::PopID();
            }
            changed = ImGui::Checkbox("Losses of a built room", &shell.built_room_loss) || changed;
        }
        if (ImGui::CollapsingHeader("Doors, windows and coverings"))
        {
            ImGui::PushID("patches");
            changed = patch_fields(shell, added_surface_, added_material_) || changed;
            ImGui::PopID();
        }
        if (ImGui::CollapsingHeader("Furniture and people"))
        {
            ImGui::PushID("furnishings");
            changed = furnishing_list_fields(shell, added_item_) || changed;
            ImGui::PopID();
        }
        if (changed)
        {
            arrangement.set_shell(shell);
        }
        return changed;
    }

    void RoomInspector::draw(const Surroundings& around, std::size_t room,
                             std::optional<SceneItem>& selected)
    {
        const SlotId slot = around.rooms.room_slot(room);
        Arrangement arrangement = around.rooms.room(room);
        bool changed = false;
        ImGui::PushItemWidth(0.62f * ImGui::GetContentRegionAvail().x);
        if (selected.has_value())
        {
            changed = draw_item(around, arrangement, selected);
        }
        else
        {
            note("Choose a cabinet, a microphone or a piece of furniture in the room to place it "
                 "by number.");
        }
        changed = draw_room(arrangement) || changed;
        if (ImGui::CollapsingHeader("Sound"))
        {
            int arrival = around.slots.get_parameter(slot, "direct_delay") >= 0.5f ? 1 : 0;
            if (ImGui::Combo(name_field("Direct").c_str(), &arrival, K_ARRIVALS))
            {
                around.slots.set_parameter(slot, "direct_delay", static_cast<float>(arrival));
            }
            readouts(around.rooms.room_node(room), arrangement.shell());
        }
        ImGui::PopItemWidth();
        if (changed)
        {
            keep_inside(arrangement);
            around.rooms.arrange_room(room, arrangement);
        }
    }
} // namespace ui
