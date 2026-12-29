/**************************************************************************/
/* file_browser.cpp                                                       */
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
 * @file file_browser.cpp
 * @brief Implements the directory browser that reports the file the user picked.
 * @author Mustafa Garip
 */

#include "ui/file_browser.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <vector>

#include <imgui.h>

#include "ui/directory_listing.hpp"
#include "ui/file_system_roots.hpp"
#include "ui/theme.hpp"

namespace ui
{
    namespace
    {
        /// @brief The listing's height in pixels, so a folder of two hundred impulse responses
        /// scrolls instead of stretching the panel.
        constexpr float K_LISTING_HEIGHT = 220.0f;

        /// @brief Names the directory one level above another.
        /// @param directory The directory; a trailing separator is ignored.
        /// @return The parent, or "" above a root of the file system.
        std::string parent_directory(const std::string& directory)
        {
            std::filesystem::path here = std::filesystem::absolute(directory);
            if (!here.has_filename())
            {
                here = here.parent_path();
            }
            const std::filesystem::path up = here.parent_path();
            return up == here ? std::string() : up.string();
        }

        /// @brief Joins a directory and one of its entries into a full path.
        /// @param directory The directory holding the entry.
        /// @param name The entry's own name.
        /// @return The full path.
        std::string child_path(const std::string& directory, const std::string& name)
        {
            return (std::filesystem::path(directory) / name).string();
        }

        /// @brief The payload type a dragged take carries, accepted by ui::ArrangementView.
        constexpr const char* K_TAKE_PAYLOAD = "TAKE_FILE_PATH";

        /// @brief Makes the row the caller has just drawn a drag source carrying a take's path.
        /// The path travels with its terminator, so the target reads it as a C string.
        /// @param path The file's full path.
        /// @param name The file's own name, shown under the pointer while it is dragged.
        void offer_as_take(const std::string& path, const std::string& name)
        {
            if (!is_take_file(path) || !ImGui::BeginDragDropSource())
            {
                return;
            }

            ImGui::SetDragDropPayload(K_TAKE_PAYLOAD, path.c_str(), path.size() + 1u);
            ImGui::TextColored(to_imvec4(palette().ink), "%s", name.c_str());
            ImGui::EndDragDropSource();
        }

        /// @brief Draws one clickable row in the listing's own color.
        /// @param label The text to show.
        /// @param color The row's color.
        /// @return True on the frame the row is clicked.
        bool listing_row(const std::string& label, Color color)
        {
            ImGui::PushStyleColor(ImGuiCol_Text, to_imvec4(color));
            const bool clicked = ImGui::Selectable(label.c_str());
            ImGui::PopStyleColor();
            return clicked;
        }

        /// @brief Draws a row for every root of the file system.
        /// @return The root whose row was clicked.
        std::optional<std::string> draw_roots()
        {
            std::optional<std::string> chosen;
            for (const std::string& root : file_system_roots())
            {
                if (listing_row(root, palette().accent))
                {
                    chosen = root;
                }
            }
            return chosen;
        }
    } // namespace

    bool is_take_file(const std::string& path)
    {
        std::string carried = std::filesystem::path(path).extension().string();
        std::transform(carried.begin(), carried.end(), carried.begin(),
                       [](unsigned char c)
                       {
                           return static_cast<char>(std::tolower(c));
                       });
        return carried == ".wav" || carried == ".mp3";
    }

    std::optional<std::string> FileBrowser(const char* id, std::string& directory,
                                           const std::string& extension)
    {
        return FileBrowser(id, directory, std::vector<std::string>{extension});
    }

    std::optional<std::string> FileBrowser(const char* id, std::string& directory,
                                           const std::vector<std::string>& extensions)
    {
        std::optional<std::string> picked;
        std::optional<std::string> next_directory;
        const std::string current = directory;

        ImGui::PushID(id);
        ImGui::TextColored(to_imvec4(palette().dim), "%s",
                           current.empty() ? "This computer" : current.c_str());
        ImGui::BeginChild("listing", ImVec2(0.0f, K_LISTING_HEIGHT), ImGuiChildFlags_Borders);
        if (current.empty())
        {
            directory = draw_roots().value_or("");
            ImGui::EndChild();
            ImGui::PopID();
            return picked;
        }

        int row = 0;
        ImGui::PushID(row++);
        if (listing_row("..", palette().accent))
        {
            next_directory = parent_directory(current);
        }
        ImGui::PopID();

        for (const DirectoryEntry& entry : list_directory(current, extensions))
        {
            ImGui::PushID(row++);
            if (entry.is_directory)
            {
                if (listing_row(entry.name + "/", palette().accent))
                {
                    next_directory = child_path(current, entry.name);
                }
            }
            else
            {
                const std::string full = child_path(current, entry.name);
                if (listing_row(entry.name, palette().ink))
                {
                    picked = full;
                }
                offer_as_take(full, entry.name);
            }
            ImGui::PopID();
        }

        ImGui::EndChild();
        ImGui::PopID();

        if (next_directory.has_value())
        {
            directory = *next_directory;
        }
        return picked;
    }
} // namespace ui
