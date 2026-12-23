/**************************************************************************/
/* top_bar.cpp                                                            */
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
 * @file top_bar.cpp
 * @brief Implements the bar over the rig.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/top_bar.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <filesystem>

#include <imgui.h>

#include "ui/file_browser.hpp"
#include "ui/theme.hpp"
#include "ui/widgets.hpp"

namespace ui
{
    namespace
    {
        /// @brief Names the preset a path holds: its file's name without the extension.
        std::string name_of(const std::string& path)
        {
            const std::size_t cut = path.find_last_of("/\\");
            const std::string file = cut == std::string::npos ? path : path.substr(cut + 1);
            return file.substr(0, file.find_last_of('.'));
        }
    } // namespace

    void TopBar::load(const std::string& path, const Surroundings& around)
    {
        std::string refusal;
        if (around.rig->load(path, refusal))
        {
            around.notice.say("Loaded " + name_of(path), Notice::Tone::Done);
        }
        else
        {
            around.notice.say("The preset was refused: " + refusal, Notice::Tone::Refused);
        }
    }

    void TopBar::draw_list(const Surroundings& around, const std::string& current)
    {
        if (!ImGui::BeginPopup("presets"))
        {
            return;
        }
        if (around.library.names().empty())
        {
            ImGui::TextDisabled("No presets yet. Save this rig to make the first one.");
        }
        std::optional<std::string> chosen;
        for (const std::string& name : around.library.names())
        {
            if (ImGui::MenuItem(name.c_str(), nullptr, name == current))
            {
                chosen = name;
            }
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Open a file..."))
        {
            browser_open_ = true;
            directory_ = directory_.empty() ? around.library.folder() : directory_;
        }
        ImGui::EndPopup();
        if (chosen.has_value())
        {
            load(around.library.path_of(*chosen), around);
        }
    }

    void TopBar::draw_save(const Surroundings& around)
    {
        if (!ImGui::BeginPopup("save"))
        {
            return;
        }
        ImGui::TextUnformatted("Save the rig as");
        if (ImGui::IsWindowAppearing())
        {
            ImGui::SetKeyboardFocusHere();
        }
        ImGui::SetNextItemWidth(18.0f * ImGui::GetFontSize());
        const bool entered = ImGui::InputText("##name", name_.data(), name_.size(),
                                              ImGuiInputTextFlags_EnterReturnsTrue);
        const std::string name = name_.data();
        const std::string refusal = PresetLibrary::refusal_of(name);
        const std::vector<std::string>& names = around.library.names();
        const bool exists = std::find(names.begin(), names.end(), name) != names.end();
        ImGui::BeginDisabled(!refusal.empty());
        const bool pressed = ImGui::Button(exists ? "Replace" : "Save");
        ImGui::EndDisabled();
        if (!refusal.empty() && !name.empty())
        {
            ImGui::TextDisabled("%s", refusal.c_str());
        }
        if ((entered || pressed) && refusal.empty())
        {
            std::string problem;
            if (around.library.make_folder(problem) &&
                around.rig->save(around.library.path_of(name), problem))
            {
                around.library.refresh();
                around.notice.say("Saved " + name, Notice::Tone::Done);
            }
            else
            {
                around.notice.say("The preset was not saved: " + problem, Notice::Tone::Refused);
            }
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    void TopBar::draw_browser(const Surroundings& around)
    {
        if (!browser_open_)
        {
            return;
        }
        const float unit = ImGui::GetFontSize();
        ImGui::SetNextWindowSize(ImVec2(40.0f * unit, 28.0f * unit), ImGuiCond_Appearing);
        if (ImGui::Begin("Open a preset", &browser_open_, ImGuiWindowFlags_NoSavedSettings))
        {
            if (const std::optional<std::string> picked =
                    FileBrowser("preset_browser", directory_, ".json"))
            {
                browser_open_ = false;
                load(*picked, around);
            }
        }
        ImGui::End();
    }

    void TopBar::draw_preset(const Canvas& canvas, const Surroundings& around)
    {
        const Palette& colors = palette();
        const std::string path = around.rig->path();
        const std::string current = path.empty() ? "" : name_of(path);
        const std::vector<std::string>& names = around.library.names();
        const auto place = std::find(names.begin(), names.end(), current);

        char number[8] = "--";
        if (place != names.end())
        {
            std::snprintf(number, sizeof(number), "%03d",
                          static_cast<int>(place - names.begin()) + 1);
        }
        canvas.fill({12.0f, 7.0f, 54.0f, 38.0f}, colors.well, 4.0f);
        canvas.text({39.0f, 26.0f}, number,
                    {FontFace::Condensed, 18.0f, colors.accent, Align::Centre});

        const Rect name{70.0f, 7.0f, 270.0f, 38.0f};
        canvas.fill(name, colors.well, 4.0f);
        const Press press = press_area(canvas, "preset", name);
        tip("Choose a preset");
        canvas.text_within({name.x + 14.0f, 26.0f}, name.w - 28.0f,
                           current.empty() ? "Unsaved rig" : current,
                           {FontFace::Condensed, 18.0f, current.empty() ? colors.dim : colors.ink});
        if (press.clicked)
        {
            around.library.refresh();
            ImGui::OpenPopup("presets");
        }
        const int step =
            step_buttons(canvas, "step", {344.0f, 7.0f, 32.0f, 38.0f}, "Step through the presets");
        const Rect save{380.0f, 7.0f, 44.0f, 38.0f};
        if (icon_button(canvas, "save_rig", save, Icon::Save, false,
                        "Save the rig as a preset"))
        {
            std::snprintf(name_.data(), name_.size(), "%s", current.c_str());
            around.library.refresh();
            ImGui::OpenPopup("save");
        }
        place_popup(canvas, name, PopupSide::Under);
        draw_list(around, current);
        place_popup(canvas, save, PopupSide::Under);
        draw_save(around);
        draw_browser(around);
        if (step != 0)
        {
            around.library.refresh();
            if (const std::optional<std::string> next = around.library.neighbour(current, step))
            {
                load(around.library.path_of(*next), around);
            }
        }
    }

    void TopBar::draw(const Canvas& canvas, float width, const Surroundings& around)
    {
        const Palette& colors = palette();
        canvas.fill({0.0f, 0.0f, width, K_HEIGHT}, colors.bar);
        canvas.fill({0.0f, K_HEIGHT - 1.0f, width, 1.0f}, colors.edge);
        ImGui::PushID("top_bar");
        if (around.rig != nullptr)
        {
            draw_preset(canvas, around);
        }
        canvas.text({0.5f * width, 26.0f}, "SushiDSP",
                    {FontFace::Condensed, 30.0f, colors.ink, Align::Centre});

        const float right = width - 12.0f;
        if (icon_button(canvas, "settings", {right - 44.0f, 7.0f, 44.0f, 38.0f}, Icon::Settings,
                        around.settings_open, "Audio device and look"))
        {
            around.settings_open = !around.settings_open;
        }
        if (icon_button(canvas, "tracks", {right - 104.0f, 7.0f, 56.0f, 38.0f}, Icon::Tracks,
                        around.page == Page::Tracks, "Record and arrange tracks"))
        {
            around.page = around.page == Page::Tracks ? Page::Gear : Page::Tracks;
        }
        const TextStyle quiet{FontFace::Regular, 14.0f, colors.dim, Align::Right};
        canvas.text({right - 118.0f, 26.0f}, around.device, quiet);
        canvas.disc({right - 130.0f - canvas.text_width(around.device, quiet), 26.0f}, 4.5f,
                    around.rig != nullptr ? colors.meter : colors.refusal);
        ImGui::PopID();
    }
} // namespace ui
