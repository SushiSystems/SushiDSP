/**************************************************************************/
/* capture_window.cpp                                                     */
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
 * @file capture_window.cpp
 * @brief Implements the window that makes a cabinet's responses from recordings of a test tone.
 * @author Mustafa Garip
 */

#include "ui/capture_window.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <utility>

#include <imgui.h>

#include "file_name.hpp"
#include "ui/theme.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds the shortest and the longest sweep that can be asked for, in seconds.
        constexpr float K_SHORTEST_SECONDS = 1.0f;
        constexpr float K_LONGEST_SECONDS = 120.0f;

        constexpr std::array<double, 3> K_RATES = {44100.0, 48000.0, 96000.0};
        constexpr std::array<const char*, 3> K_RATE_NAMES = {"44.1 kHz", "48 kHz", "96 kHz"};

        /// @brief Draws the field the length of the sweep is dragged or typed in.
        void draw_length(float& seconds)
        {
            ImGui::SetNextItemWidth(9.0f * ImGui::GetFontSize());
            ImGui::DragFloat("##length", &seconds, 0.25f, K_SHORTEST_SECONDS, K_LONGEST_SECONDS,
                             "%.4g s", ImGuiSliderFlags_AlwaysClamp);
            ImGui::SetItemTooltip("The sweep's length, from 1 to 120 seconds.\n"
                                  "Drag, or double click to type.\n"
                                  "Twice the length hears about 3 dB less of the noise.");
        }

        /// @brief Draws one of a few choices as a list that folds out.
        void draw_choice(const char* id, const std::array<const char*, 3>& names, int& choice)
        {
            ImGui::SetNextItemWidth(6.0f * ImGui::GetFontSize());
            ImGui::Combo(id, &choice, names.data(), static_cast<int>(names.size()));
        }

        /// @brief Draws a wrapped line in a colour.
        void draw_line(const std::string& line, const Color& color)
        {
            ImGui::PushTextWrapPos(0.0f);
            ImGui::PushStyleColor(ImGuiCol_Text, to_imvec4(color));
            ImGui::TextUnformatted(line.c_str());
            ImGui::PopStyleColor();
            ImGui::PopTextWrapPos();
        }
    } // namespace

    CaptureWindow::CaptureWindow(SushiDSP::host::AudioFiles& files) : capture_(files), worker_(capture_)
    {
    }

    void CaptureWindow::open(std::string folder)
    {
        folder_ = std::move(folder);
        is_open_ = true;
    }

    void CaptureWindow::close() noexcept
    {
        is_open_ = false;
        adds_when_done_ = false;
        dialog_.close();
    }

    bool CaptureWindow::is_open() const noexcept
    {
        return is_open_;
    }

    bool CaptureWindow::is_working() const noexcept
    {
        return worker_.is_working();
    }

    void CaptureWindow::wait_until_idle() const
    {
        worker_.wait_until_idle();
    }

    void CaptureWindow::forget_result()
    {
        result_ = {};
        has_result_ = false;
        line_.clear();
    }

    void CaptureWindow::set_tone(const std::string& path)
    {
        if (!is_working())
        {
            tone_path_ = path;
            forget_result();
        }
    }

    void CaptureWindow::add_recording(const std::string& path)
    {
        const bool is_there =
            std::find(recordings_.begin(), recordings_.end(), path) != recordings_.end();
        if (!is_working() && !is_there)
        {
            recordings_.push_back(path);
            forget_result();
        }
    }

    void CaptureWindow::ask_for_file(Purpose purpose)
    {
        purpose_ = purpose;
        const bool saves = purpose == Purpose::SaveTone;
        const char* const title = saves                            ? "Save the test tone"
                                  : purpose == Purpose::ChooseTone ? "Choose the test tone"
                                                                   : "Choose a recording";
        dialog_.open(
            {title, saves ? "Save" : "Open", folder_, {".wav"}, saves ? "test tone" : "", saves});
    }

    void CaptureWindow::save_tone(const std::string& path)
    {
        SushiDSP::SweepDesign design;
        design.seconds = static_cast<double>(seconds_);
        design.sample_rate = K_RATES[static_cast<std::size_t>(rate_choice_)];
        const std::string refusal = capture_.write_tone(design, path);
        if (refusal.empty())
        {
            set_tone(path);
        }
        line_ = refusal;
    }

    void CaptureWindow::draw_dialog()
    {
        const std::optional<std::string> path = dialog_.draw();
        if (!path.has_value())
        {
            return;
        }
        folder_ = dialog_.directory();
        switch (purpose_)
        {
        case Purpose::SaveTone:
            save_tone(*path);
            break;
        case Purpose::ChooseTone:
            set_tone(*path);
            break;
        case Purpose::AddRecording:
            add_recording(*path);
            break;
        }
    }

    void CaptureWindow::start()
    {
        forget_result();
        SushiDSP::ResponseFormat format;
        format.mode = mode_;
        worker_.start(tone_path_, recordings_, format);
    }

    void CaptureWindow::hand_over(const Adder& add)
    {
        std::size_t added = 0;
        for (const CaptureRow& row : result_.rows)
        {
            if (row.written.empty())
            {
                continue;
            }
            const std::string refusal = add(row.written);
            if (!refusal.empty())
            {
                line_ = row.name + ": " + refusal;
                return;
            }
            ++added;
        }
        line_ = "Added to the cabinet: " + std::to_string(added) + ".";
    }

    void CaptureWindow::collect(const Adder& add)
    {
        std::optional<CaptureResult> finished = worker_.take_result();
        if (!finished.has_value())
        {
            return;
        }
        result_ = std::move(*finished);
        has_result_ = result_.refusal.empty();
        line_ = result_.refusal;
        if (std::exchange(adds_when_done_, false) && has_result_)
        {
            hand_over(add);
        }
    }

    void CaptureWindow::draw_tone()
    {
        ImGui::SeparatorText("1. Play this tone through the cabinet and record it");
        draw_length(seconds_);
        ImGui::SameLine();
        draw_choice("##rate", K_RATE_NAMES, rate_choice_);
        ImGui::SameLine();
        if (ImGui::Button("Save the tone..."))
        {
            ask_for_file(Purpose::SaveTone);
        }
        ImGui::SameLine();
        if (ImGui::Button("Use another tone..."))
        {
            ask_for_file(Purpose::ChooseTone);
        }
        draw_line(tone_path_.empty() ? "No tone is chosen yet."
                                     : "Tone: " + file_name_of(tone_path_),
                  palette().dim);
    }

    void CaptureWindow::draw_recordings()
    {
        ImGui::SeparatorText("2. Add the recordings, one file for each microphone");
        if (has_result_)
        {
            for (const CaptureRow& row : result_.rows)
            {
                ImGui::TextUnformatted(row.name.c_str());
                const Palette& colors = palette();
                draw_line(row.line, row.written.empty() ? colors.refusal
                                    : row.is_doubtful   ? colors.notice
                                                        : colors.dim);
            }
        }
        else
        {
            std::size_t removed = recordings_.size();
            for (std::size_t index = 0; index < recordings_.size(); ++index)
            {
                ImGui::PushID(static_cast<int>(index));
                removed = ImGui::SmallButton("Remove") ? index : removed;
                ImGui::PopID();
                ImGui::SameLine();
                ImGui::TextUnformatted(file_name_of(recordings_[index]).c_str());
            }
            if (removed < recordings_.size())
            {
                recordings_.erase(recordings_.begin() + static_cast<std::ptrdiff_t>(removed));
            }
        }
        if (ImGui::Button("Add a recording..."))
        {
            ask_for_file(Purpose::AddRecording);
        }
        if (has_result_)
        {
            ImGui::SameLine();
            if (ImGui::Button("Start over"))
            {
                recordings_.clear();
                forget_result();
            }
        }
    }

    void CaptureWindow::draw_result(const Adder& add)
    {
        ImGui::SeparatorText("3. Make the responses");
        const SushiDSP::ResponseMode before = mode_;
        if (ImGui::RadioButton("Ready to use", mode_ == SushiDSP::ResponseMode::Ready))
        {
            mode_ = SushiDSP::ResponseMode::Ready;
        }
        ImGui::SameLine();
        if (ImGui::RadioButton("Raw", mode_ == SushiDSP::ResponseMode::Raw))
        {
            mode_ = SushiDSP::ResponseMode::Raw;
        }
        if (mode_ != before)
        {
            forget_result();
        }
        const bool can_start = !tone_path_.empty() && !recordings_.empty();
        ImGui::BeginDisabled(!can_start || has_result_);
        if (ImGui::Button("Write WAV"))
        {
            start();
        }
        ImGui::EndDisabled();
        ImGui::SameLine();
        // A raw response keeps its lead and its level, which a cabinet would play as they are.
        ImGui::BeginDisabled(!can_start || is_working() || mode_ == SushiDSP::ResponseMode::Raw);
        if (ImGui::Button("Add to this cabinet"))
        {
            if (has_result_)
            {
                hand_over(add);
            }
            else
            {
                adds_when_done_ = true;
                start();
            }
        }
        ImGui::EndDisabled();
    }

    void CaptureWindow::draw(const Adder& add)
    {
        collect(add);
        if (!is_open_)
        {
            return;
        }
        const float unit = ImGui::GetFontSize();
        const ImGuiViewport* const viewport = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(ImVec2(viewport->WorkPos.x + 0.5f * viewport->WorkSize.x,
                                       viewport->WorkPos.y + 0.5f * viewport->WorkSize.y),
                                ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(ImVec2(38.0f * unit, 24.0f * unit), ImGuiCond_Appearing);
        bool stays_open = true;
        if (ImGui::Begin("Capture a cabinet", &stays_open,
                         ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoCollapse))
        {
            ImGui::BeginDisabled(is_working());
            draw_tone();
            draw_recordings();
            draw_result(add);
            ImGui::EndDisabled();
            if (is_working())
            {
                draw_line("Working...", palette().dim);
            }
            else if (!line_.empty())
            {
                draw_line(line_, palette().notice);
            }
            else if (has_result_)
            {
                draw_line("The responses stand beside their recordings.", palette().dim);
            }
        }
        ImGui::End();
        draw_dialog();
        if (!stays_open)
        {
            close();
        }
    }
} // namespace ui
