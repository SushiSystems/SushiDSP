/**************************************************************************/
/* project_files.cpp                                                      */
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
 * @file project_files.cpp
 * @brief Implements the windows a project is opened, saved, exported and closed through.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/project_files.hpp"

#include <utility>

#include <imgui.h>

#include "file_name.hpp"
#include "session_file.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds one line of the export's format list.
        struct FormatChoice
        {
                const char* name;            ///< Holds what the list says.
                const char* extension;       ///< Holds the file's extension.
                BounceFormat format;         ///< Holds the file's kind.
                int mp3_kilobits_per_second; ///< Holds an MP3's bit rate.
        };

        /// @brief Lists the formats; an export offers those the project can write.
        constexpr FormatChoice K_FORMATS[] = {
            {"WAV, 16-bit", ".wav", BounceFormat::Wav16, 320},
            {"WAV, 32-bit float", ".wav", BounceFormat::Wav32Float, 320},
            {"MP3, 320 kbit/s", ".mp3", BounceFormat::Mp3, 320},
            {"MP3, 192 kbit/s", ".mp3", BounceFormat::Mp3, 192}};

        /// @brief Holds the titles of the questions, which name their windows.
        constexpr const char* K_UNSAVED = "Unsaved work";
        constexpr const char* K_LEFT_BEHIND = "Work from the last time";
        constexpr const char* K_EXPORT = "Export the mix";

        /// @brief Opens a question in the middle of the window while it is asked.
        /// @return True while its content is to be drawn; ImGui::EndPopup() then follows.
        bool begin_question(const char* title, bool is_asked)
        {
            if (is_asked && !ImGui::IsPopupOpen(title))
            {
                ImGui::OpenPopup(title);
            }
            const ImGuiViewport* viewport = ImGui::GetMainViewport();
            ImGui::SetNextWindowPos(ImVec2(viewport->WorkPos.x + 0.5f * viewport->WorkSize.x,
                                           viewport->WorkPos.y + 0.5f * viewport->WorkSize.y),
                                    ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
            return ImGui::BeginPopupModal(title, nullptr,
                                          ImGuiWindowFlags_AlwaysAutoResize |
                                              ImGuiWindowFlags_NoSavedSettings);
        }

        /// @brief Names a project for a question or a new file.
        std::string project_name(const ProjectDesk& project)
        {
            const std::string stem = file_stem_of(project.path());
            return stem.empty() ? "project" : stem;
        }
    } // namespace

    ProjectFiles::ProjectFiles(std::string folder) : folder_(std::move(folder))
    {

    }

    void ProjectFiles::start_new(ProjectDesk& project)
    {
        leave(project, Step::New);
    }

    void ProjectFiles::open(ProjectDesk& project)
    {
        leave(project, Step::Open);
    }

    void ProjectFiles::close(ProjectDesk& project)
    {
        leave(project, Step::Close);
    }

    bool ProjectFiles::is_closed() const noexcept
    {
        return is_closed_;
    }

    void ProjectFiles::save(ProjectDesk& project, Notice& notice)
    {
        if (project.path().empty())
        {
            save_as(project);
            return;
        }
        save_to(project, project.path(), notice);
    }

    void ProjectFiles::save_as(const ProjectDesk& project)
    {
        choosing_ = Step::Save;
        dialog_.open({"Save the project", "Save", folder_, {K_PROJECT_FILE_EXTENSION},
                      project_name(project), true});
    }

    void ProjectFiles::export_mix(const ProjectDesk& project)
    {
        format_open_ = !project.exporting();
    }

    void ProjectFiles::leave(ProjectDesk& project, Step step)
    {
        after_save_ = Step::None;
        if (project.has_unsaved_work())
        {
            asked_ = step;
            return;
        }
        take(project, step);
    }

    void ProjectFiles::take(ProjectDesk& project, Step step)
    {
        switch (step)
        {
        case Step::New:
            project.start_new();
            break;
        case Step::Open:
            choosing_ = Step::Open;
            dialog_.open({"Open a project", "Open", folder_, {K_PROJECT_FILE_EXTENSION}, "",
                          false});
            break;
        case Step::Close:
            is_closed_ = true;
            break;
        case Step::None:
        case Step::Save:
        case Step::Export:
            break;
        }
    }

    void ProjectFiles::save_to(ProjectDesk& project, const std::string& path, Notice& notice)
    {
        const Step next = std::exchange(after_save_, Step::None);
        std::string problem;
        if (!project.save(path, problem))
        {
            notice.say("The project was not saved: " + problem, Notice::Tone::Refused);
            return;
        }
        notice.say("Saved " + file_name_of(path), Notice::Tone::Done);
        take(project, next);
    }

    void ProjectFiles::draw_unsaved(ProjectDesk& project, Notice& notice)
    {
        if (!begin_question(K_UNSAVED, asked_ != Step::None))
        {
            return;
        }
        ImGui::Text("Save what you changed in \"%s\"?", project_name(project).c_str());
        ImGui::Spacing();
        const bool saves = ImGui::Button("Save");
        ImGui::SameLine();
        const bool drops = ImGui::Button("Don't save");
        ImGui::SameLine();
        const bool stays = ImGui::Button("Cancel") || ImGui::IsKeyPressed(ImGuiKey_Escape);
        if (saves || drops || stays)
        {
            const Step step = std::exchange(asked_, Step::None);
            ImGui::CloseCurrentPopup();
            if (saves)
            {
                after_save_ = step;
                save(project, notice);
            }
            else if (drops)
            {
                take(project, step);
            }
        }
        ImGui::EndPopup();
    }

    void ProjectFiles::draw_left_behind(ProjectDesk& project, Notice& notice) const
    {
        if (!begin_question(K_LEFT_BEHIND, project.was_left_behind()))
        {
            return;
        }
        ImGui::TextUnformatted("The program ended last time before your work was saved.");
        ImGui::TextUnformatted("A copy of it was kept.");
        ImGui::Spacing();
        if (ImGui::Button("Bring it back"))
        {
            std::string problem;
            if (project.bring_back(problem))
            {
                notice.say("Your work is back. Save it to keep it.", Notice::Tone::Done);
            }
            else
            {
                notice.say("The copy could not be opened: " + problem, Notice::Tone::Refused);
            }
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Throw it away"))
        {
            project.drop_left_behind();
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    void ProjectFiles::draw_export(ProjectDesk& project, Notice& notice)
    {
        std::string problem;
        if (project.take_export_result(problem))
        {
            notice.say(problem.empty() ? "Exported " + file_name_of(exported_)
                                       : "The export failed: " + problem,
                       problem.empty() ? Notice::Tone::Done : Notice::Tone::Refused);
        }
        if (!begin_question(K_EXPORT, format_open_))
        {
            return;
        }
        for (std::size_t index = 0; index < IM_ARRAYSIZE(K_FORMATS); ++index)
        {
            if (project.can_export(K_FORMATS[index].format) &&
                ImGui::RadioButton(K_FORMATS[index].name, export_format_ == index))
            {
                export_format_ = index;
            }
        }
        ImGui::Spacing();
        const bool goes_on = ImGui::Button("Choose the file");
        ImGui::SameLine();
        if (goes_on || ImGui::Button("Cancel") || ImGui::IsKeyPressed(ImGuiKey_Escape))
        {
            format_open_ = false;
            ImGui::CloseCurrentPopup();
        }
        if (goes_on)
        {
            choosing_ = Step::Export;
            dialog_.open({"Export to a file", "Export", folder_, {K_FORMATS[export_format_].extension},
                          project_name(project), true});
        }
        ImGui::EndPopup();
    }

    void ProjectFiles::draw(ProjectDesk& project, Notice& notice)
    {
        draw_left_behind(project, notice);
        draw_unsaved(project, notice);
        draw_export(project, notice);
        const std::optional<std::string> chosen = dialog_.draw();
        if (!chosen.has_value())
        {
            // A dialog closed without a file ends what waited for it.
            after_save_ = dialog_.is_open() || asked_ != Step::None ? after_save_ : Step::None;
            return;
        }
        folder_ = dialog_.directory();
        std::string problem;
        switch (std::exchange(choosing_, Step::None))
        {
        case Step::Open:
            if (project.open(*chosen, problem))
            {
                notice.say("Opened " + file_name_of(*chosen), Notice::Tone::Done);
            }
            else
            {
                notice.say("The project was not opened: " + problem, Notice::Tone::Refused);
            }
            break;
        case Step::Save:
            save_to(project, *chosen, notice);
            break;
        case Step::Export:
        {
            const FormatChoice& format = K_FORMATS[export_format_];
            exported_ = *chosen;
            if (!project.start_export({*chosen, format.format, format.mp3_kilobits_per_second},
                                      problem))
            {
                notice.say("The export did not start: " + problem, Notice::Tone::Refused);
            }
            break;
        }
        case Step::None:
        case Step::New:
        case Step::Close:
            break;
        }
    }
} // namespace ui
