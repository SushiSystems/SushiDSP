/**************************************************************************/
/* project_bar.cpp                                                        */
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
 * @file project_bar.cpp
 * @brief Implements the bar over the lanes with the project and the edits.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/project_bar.hpp"

#include <string>

#include <imgui.h>

#include "file_name.hpp"
#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the top and the height of the bar's buttons.
        constexpr float K_TOP = 7.0f;
        constexpr float K_TALL = 30.0f;

        /// @brief Holds a button's color while it is on.
        std::optional<Color> lit(bool is_on)
        {
            return is_on ? std::optional<Color>(palette().accent) : std::nullopt;
        }

        /// @brief Draws the menu of the project's files.
        std::optional<Command> draw_menu(const Canvas& canvas)
        {
            std::optional<Command> asked;
            const Rect button{12.0f, K_TOP, 76.0f, K_TALL};
            if (text_button(canvas, "project", button, "Project", std::nullopt,
                            "New, open, save, import"))
            {
                ImGui::OpenPopup("project_menu");
            }
            place_popup(canvas, button, PopupSide::Under);
            if (!ImGui::BeginPopup("project_menu"))
            {
                return asked;
            }
            const auto item = [&asked](const char* label, const char* key, Command command)
            {
                if (ImGui::MenuItem(label, key))
                {
                    asked = command;
                }
            };
            item("New", nullptr, Command::NewProject);
            item("Open...", nullptr, Command::Open);
            item("Save", "Ctrl+S", Command::Save);
            item("Save as...", nullptr, Command::SaveAs);
            ImGui::Separator();
            item("Put an audio file on the track...", nullptr, Command::Import);
            item("Export the mix...", nullptr, Command::Export);
            ImGui::EndPopup();
            return asked;
        }

        /// @brief Draws undo and redo, and what is done to the selected clips.
        std::optional<Command> draw_edits(const Canvas& canvas, float x,
                                          const ArrangementDesk& clips, bool has_selection)
        {
            std::optional<Command> asked;
            const Canvas dimmed = canvas.faded(0.4f);
            if (icon_button(clips.can_undo() ? canvas : dimmed, "undo", {x, K_TOP, 34.0f, K_TALL},
                            Icon::Undo, false, "Undo (Ctrl+Z)"))
            {
                asked = Command::Undo;
            }
            if (icon_button(clips.can_redo() ? canvas : dimmed, "redo",
                            {x + 38.0f, K_TOP, 34.0f, K_TALL}, Icon::Redo, false,
                            "Do it again (Ctrl+Y)"))
            {
                asked = Command::Redo;
            }
            if (text_button(canvas, "split", {x + 84.0f, K_TOP, 48.0f, K_TALL}, "Split",
                            std::nullopt,
                            "Cut the selected clips at the playhead, or every clip there (S)"))
            {
                asked = Command::Split;
            }
            const Canvas& selected = has_selection ? canvas : dimmed;
            if (text_button(selected, "duplicate", {x + 136.0f, K_TOP, 78.0f, K_TALL}, "Duplicate",
                            std::nullopt, "Repeat the selected clips after them (Ctrl+D)"))
            {
                asked = Command::Duplicate;
            }
            if (text_button(selected, "remove", {x + 218.0f, K_TOP, 58.0f, K_TALL}, "Delete",
                            std::nullopt, "Take the selected clips off their lanes (Delete)"))
            {
                asked = Command::Remove;
            }
            return asked;
        }

        /// @brief Draws the switches of the grid and of the view.
        void draw_switches(const Canvas& canvas, float x, TimelineLook& look)
        {
            if (text_button(canvas, "snap", {x, K_TOP, 50.0f, K_TALL}, "Snap",
                            lit(look.is_snapping),
                            "Lay clips against the grid. Alt lets one go free while it is dragged"))
            {
                look.is_snapping = !look.is_snapping;
            }
            const bool is_triplet = look.feel == GridFeel::Triplet;
            if (text_button(canvas, "triplets", {x + 54.0f, K_TOP, 68.0f, K_TALL}, "Triplets",
                            lit(is_triplet), "Divide the beats of the grid in three"))
            {
                look.feel = is_triplet ? GridFeel::Straight : GridFeel::Triplet;
            }
            if (text_button(canvas, "follow", {x + 126.0f, K_TOP, 58.0f, K_TALL}, "Follow",
                            lit(look.is_following), "Keep the playhead in view"))
            {
                look.is_following = !look.is_following;
            }
        }

        /// @brief Draws the zoom.
        std::optional<Command> draw_zoom(const Canvas& canvas, float x)
        {
            std::optional<Command> asked;
            if (text_button(canvas, "zoom_out", {x, K_TOP, 30.0f, K_TALL}, "-", std::nullopt,
                            "Show more of the song (Ctrl+wheel)"))
            {
                asked = Command::ZoomOut;
            }
            if (text_button(canvas, "zoom_in", {x + 34.0f, K_TOP, 30.0f, K_TALL}, "+", std::nullopt,
                            "Show it larger (Ctrl+wheel)"))
            {
                asked = Command::ZoomIn;
            }
            if (text_button(canvas, "show_all", {x + 68.0f, K_TOP, 38.0f, K_TALL}, "All",
                            std::nullopt, "Show the whole song"))
            {
                asked = Command::ShowAll;
            }
            return asked;
        }
    } // namespace

    std::optional<Command> draw_project_bar(const Canvas& canvas, float width,
                                            const ProjectDesk& project,
                                            const ArrangementDesk& clips, TracksState& state)
    {
        const Palette& colors = palette();
        canvas.fill({0.0f, 0.0f, width, K_PROJECT_BAR_HEIGHT}, colors.bar);
        canvas.fill({0.0f, K_PROJECT_BAR_HEIGHT - 1.0f, width, 1.0f}, colors.edge);
        ImGui::PushID("project_bar");
        std::optional<Command> asked = draw_menu(canvas);
        const auto take = [&asked](std::optional<Command> command)
        {
            asked = command.has_value() ? command : asked;
        };
        const std::string name = file_stem_of(project.path());
        canvas.text_within({98.0f, 0.5f * K_PROJECT_BAR_HEIGHT}, 168.0f,
                           name.empty() ? "Not saved yet" : name,
                           {FontFace::Condensed, 18.0f, name.empty() ? colors.dim : colors.ink});
        take(draw_edits(canvas, 280.0f, clips, !state.editor.selection().empty()));
        draw_switches(canvas, 580.0f, state.look);
        take(draw_zoom(canvas, 788.0f));

        const Rect exporting{width - 218.0f, K_TOP, 120.0f, K_TALL};
        if (project.exporting())
        {
            canvas.fill(exporting, colors.well, 4.0f);
            canvas.fill({exporting.x, exporting.y, exporting.w * project.export_progress(),
                         exporting.h},
                        with_opacity(colors.accent, 0.5f), 4.0f);
            canvas.text(exporting.centre(), "Exporting",
                        {FontFace::Condensed, 15.0f, colors.ink, Align::Centre});
        }
        else if (text_button(canvas, "export", exporting, "Export", std::nullopt,
                             "Write the mix of every track into a file"))
        {
            take(Command::Export);
        }
        if (text_button(canvas, "master", {width - 92.0f, K_TOP, 80.0f, K_TALL}, "Master",
                        lit(state.has_master), "Show the master strip"))
        {
            state.has_master = !state.has_master;
        }
        ImGui::PopID();
        return asked;
    }
} // namespace ui
