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
#include "ui/tracks_menus.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the top and the height of the bar's buttons.
        constexpr float K_TOP = 7.0f;
        constexpr float K_TALL = 30.0f;

        /// @brief Holds the width of the buttons at the bar's right end.
        constexpr float K_TOOLS = 392.0f;

        /// @brief Draws the menus. While one is open the pointer opens another by going over it.
        /// @param x Receives the right end of the last title.
        std::optional<Command> draw_menus(const Canvas& canvas, const TracksDesks& desks,
                                          const TracksState& state, float& x)
        {
            std::optional<Command> asked;
            const Vec2 pointer = canvas.from_screen(ImGui::GetIO().MousePos);
            bool has_open = false;
            for (const TracksMenu menu : K_BAR_MENUS)
            {
                has_open = has_open || ImGui::IsPopupOpen(title_of(menu));
            }
            for (const TracksMenu menu : K_BAR_MENUS)
            {
                const char* const title = title_of(menu);
                const Rect button{x, K_TOP, title_width_of(menu), K_TALL};
                x += button.w + 2.0f;
                const bool is_open = ImGui::IsPopupOpen(title);
                ImGui::PushID("title");
                const bool is_clicked =
                    text_button(canvas, title, button, title,
                                is_open ? std::optional<Color>(palette().accent) : std::nullopt,
                                "");
                ImGui::PopID();
                if (is_clicked || (has_open && !is_open && button.holds(pointer)))
                {
                    ImGui::OpenPopup(title);
                }
                place_popup(canvas, button, PopupSide::Under);
                if (ImGui::BeginPopup(title))
                {
                    const std::optional<Command> chosen = draw_menu_items(menu, desks, state);
                    asked = chosen.has_value() ? chosen : asked;
                    ImGui::EndPopup();
                }
            }
            return asked;
        }

        /// @brief Holds one button at the bar's right end.
        struct Tool
        {
                Command command;   ///< Holds what it asks for.
                const char* label; ///< Holds its word; "" for an icon.
                float width;       ///< Holds its width.
                float gap;         ///< Holds the space before it.
                const char* help;  ///< Holds the line shown on hover, without the key.
                Icon icon = Icon::Undo; ///< Holds its icon, for one without a word.
        };

        /// @brief Lists the buttons from the left.
        constexpr Tool K_TOOL_LIST[] = {
            {Command::Undo, "", 34.0f, 0.0f, "Undo", Icon::Undo},
            {Command::Redo, "", 34.0f, 4.0f, "Do it again", Icon::Redo},
            {Command::Split, "Split", 48.0f, 14.0f,
             "Cut the selected clips at the playhead, or every clip there"},
            {Command::Snap, "Snap", 50.0f, 14.0f,
             "Lay clips against the grid. Alt lets one go free while it is dragged"},
            {Command::Follow, "Follow", 58.0f, 4.0f, "Keep the playhead in view"},
            {Command::ZoomOut, "-", 30.0f, 14.0f, "Show more of the song (Ctrl+wheel)"},
            {Command::ZoomIn, "+", 30.0f, 4.0f, "Show it larger (Ctrl+wheel)"},
            {Command::ShowAll, "All", 38.0f, 4.0f, "Show the whole song"}};

        /// @brief Draws the buttons of what is used most.
        std::optional<Command> draw_tools(const Canvas& canvas, float x, const TracksDesks& desks,
                                          const TracksState& state)
        {
            std::optional<Command> asked;
            for (const Tool& tool : K_TOOL_LIST)
            {
                x += tool.gap;
                const Rect button{x, K_TOP, tool.width, K_TALL};
                x += tool.width;
                const CommandState now = state_of(tool.command, desks, state);
                const Canvas face = now.is_available ? canvas : canvas.faded(0.4f);
                const std::optional<Color> lit =
                    now.is_on ? std::optional<Color>(palette().accent) : std::nullopt;
                const char* const id = name_of(tool.command);
                const std::string help = with_key(tool.help, tool.command);
                const bool is_clicked =
                    tool.label[0] == '\0'
                        ? icon_button(face, id, button, tool.icon, now.is_on, help)
                        : text_button(face, id, button, tool.label, lit, help);
                if (is_clicked && now.is_available)
                {
                    asked = tool.command;
                }
            }
            return asked;
        }

        /// @brief Draws how far the running export is.
        void draw_progress(const Canvas& canvas, const Rect& rect, float progress)
        {
            const Palette& colors = palette();
            canvas.fill(rect, colors.well, 4.0f);
            canvas.fill({rect.x, rect.y, rect.w * progress, rect.h},
                        with_opacity(colors.accent, 0.5f), 4.0f);
            canvas.text(rect.centre(), "Exporting",
                        {FontFace::Condensed, 15.0f, colors.ink, Align::Centre});
        }
    } // namespace

    std::optional<Command> draw_project_bar(const Canvas& canvas, float width,
                                            const TracksDesks& desks, const TracksState& state)
    {
        const Palette& colors = palette();
        canvas.fill({0.0f, 0.0f, width, K_PROJECT_BAR_HEIGHT}, colors.bar);
        canvas.fill({0.0f, K_PROJECT_BAR_HEIGHT - 1.0f, width, 1.0f}, colors.edge);
        ImGui::PushID("project_bar");
        float x = 8.0f;
        std::optional<Command> asked = draw_menus(canvas, desks, state, x);
        const float tools = width - K_TOOLS;
        const bool is_exporting = desks.project.exporting();
        const std::string name = file_stem_of(desks.project.path());
        canvas.text_within({x + 16.0f, 0.5f * K_PROJECT_BAR_HEIGHT},
                           tools - x - (is_exporting ? 170.0f : 32.0f),
                           name.empty() ? "Not saved yet" : name,
                           {FontFace::Condensed, 18.0f, name.empty() ? colors.dim : colors.ink});
        if (is_exporting)
        {
            draw_progress(canvas, {tools - 140.0f, K_TOP, 120.0f, K_TALL},
                          desks.project.export_progress());
        }
        const std::optional<Command> pressed = draw_tools(canvas, tools, desks, state);
        ImGui::PopID();
        return pressed.has_value() ? pressed : asked;
    }
} // namespace ui
