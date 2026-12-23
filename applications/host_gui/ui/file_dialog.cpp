/**************************************************************************/
/* file_dialog.cpp                                                        */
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
 * @file file_dialog.cpp
 * @brief Implements the window a file is chosen in.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/file_dialog.hpp"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdio>
#include <utility>

#include <imgui.h>

#include "file_name.hpp"
#include "ui/file_browser.hpp"
#include "ui/theme.hpp"

namespace ui
{
    namespace
    {
        /// @brief Returns a text in small letters.
        std::string lowercased(std::string text)
        {
            std::transform(text.begin(), text.end(), text.begin(),
                           [](unsigned char letter)
                           {
                               return static_cast<char>(std::tolower(letter));
                           });
            return text;
        }

        /// @brief Reports whether a text ends with an extension, whatever its case.
        bool has_extension(const std::string& name, const std::string& extension)
        {
            return name.size() > extension.size() &&
                   lowercased(name.substr(name.size() - extension.size())) == extension;
        }

        /// @brief Reports whether a folder lists a file, whatever its case.
        bool holds_file(const std::string& directory, const std::string& extension,
                        const std::string& name)
        {
            const std::vector<DirectoryEntry> entries = list_directory(directory, extension);
            return std::any_of(entries.begin(), entries.end(),
                               [&name](const DirectoryEntry& entry)
                               {
                                   return !entry.is_directory &&
                                          lowercased(entry.name) == lowercased(name);
                               });
        }
    } // namespace

    void FileDialog::open(FileRequest request)
    {
        request_ = std::move(request);
        std::snprintf(name_.data(), name_.size(), "%s", request_.name.c_str());
        is_open_ = true;
        asks_ = false;
    }

    bool FileDialog::is_open() const noexcept
    {
        return is_open_;
    }

    void FileDialog::close() noexcept
    {
        is_open_ = false;
    }

    const std::string& FileDialog::directory() const noexcept
    {
        return request_.directory;
    }

    std::string FileDialog::named_path() const
    {
        std::string name = name_.data();
        if (!has_extension(name, request_.extensions.front()))
        {
            name += request_.extensions.front();
        }
        return path_in(request_.directory, name);
    }

    std::optional<std::string> FileDialog::draw_name()
    {
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted("Name");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(-7.0f * ImGui::GetFontSize());
        const bool entered = ImGui::InputText("##name", name_.data(), name_.size(),
                                              ImGuiInputTextFlags_EnterReturnsTrue);
        if (ImGui::IsItemEdited())
        {
            asks_ = false;
        }
        ImGui::SameLine();
        ImGui::BeginDisabled(name_[0] == '\0');
        const bool pressed = ImGui::Button(request_.action.c_str(), ImVec2(-1.0f, 0.0f));
        ImGui::EndDisabled();
        const std::string path = named_path();
        if ((entered || pressed) && name_[0] != '\0')
        {
            if (!holds_file(request_.directory, request_.extensions.front(), file_name_of(path)))
            {
                return path;
            }
            asks_ = true;
        }
        if (!asks_)
        {
            // The window takes its height when it opens, so the question's row is always there.
            ImGui::Dummy(ImVec2(0.0f, ImGui::GetFrameHeight()));
            return std::nullopt;
        }
        const bool replaces = ImGui::Button("Replace it");
        ImGui::SameLine();
        const bool keeps = ImGui::Button("Keep it");
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::TextColored(to_imvec4(palette().notice), "%s is there already.",
                           file_name_of(path).c_str());
        asks_ = !keeps;
        return replaces ? std::optional<std::string>(path) : std::nullopt;
    }

    std::optional<std::string> FileDialog::draw()
    {
        if (!is_open_)
        {
            return std::nullopt;
        }
        const float unit = ImGui::GetFontSize();
        const ImGuiViewport* viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(ImVec2(viewport->WorkPos.x + 0.5f * viewport->WorkSize.x,
                                       viewport->WorkPos.y + 0.5f * viewport->WorkSize.y),
                                ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(ImVec2(42.0f * unit, 0.0f), ImGuiCond_Appearing);
        std::optional<std::string> chosen;
        if (ImGui::Begin(request_.title.c_str(), &is_open_,
                         ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoCollapse))
        {
            const std::optional<std::string> picked =
                FileBrowser("files", request_.directory, request_.extensions);
            if (request_.is_new)
            {
                if (picked.has_value())
                {
                    std::snprintf(name_.data(), name_.size(), "%s", file_name_of(*picked).c_str());
                    asks_ = false;
                }
                chosen = draw_name();
            }
            else
            {
                chosen = picked;
            }
        }
        ImGui::End();
        is_open_ = is_open_ && !chosen.has_value();
        return chosen;
    }
} // namespace ui
