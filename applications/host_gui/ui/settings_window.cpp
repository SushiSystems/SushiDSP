/**************************************************************************/
/* settings_window.cpp                                                    */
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
 * @file settings_window.cpp
 * @brief Implements the window that chooses the audio device and the look.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/settings_window.hpp"

#include <algorithm>
#include <cstddef>
#include <utility>

#include <imgui.h>

#include "ui/theme.hpp"

namespace ui
{
    namespace
    {
        using SushiDSP::ChannelSelection;

        /// @brief Holds the longest delay the field takes, in milliseconds.
        constexpr float K_MOST_LATENCY_MS = 100.0f;

        /// @brief Draws a radio button for one value of a choice.
        template <typename Value>
        void radio(const char* label, Value& chosen, Value value)
        {
            if (ImGui::RadioButton(label, chosen == value))
            {
                chosen = value;
            }
        }
    } // namespace

    SettingsWindow::SettingsWindow(std::vector<std::string> drivers,
                                   const HostSettings& remembered)
        : drivers_(std::move(drivers)), choice_(remembered.device.value_or(DeviceChoice())),
          extra_latency_ms_(static_cast<float>(remembered.extra_latency_ms))
    {

    }

    const DeviceChoice& SettingsWindow::choice() const noexcept
    {
        return choice_;
    }

    double SettingsWindow::extra_latency_ms() const noexcept
    {
        return static_cast<double>(extra_latency_ms_);
    }

    void SettingsWindow::draw_latency()
    {
        ImGui::SeparatorText("Recording");
        ImGui::SetNextItemWidth(9.0f * ImGui::GetFontSize());
        if (ImGui::InputFloat("Hidden delay, ms", &extra_latency_ms_, 0.5f, 2.0f, "%.1f"))
        {
            extra_latency_ms_ = std::clamp(extra_latency_ms_, 0.0f, K_MOST_LATENCY_MS);
        }
        ImGui::PushStyleColor(ImGuiCol_Text, to_imvec4(palette().dim));
        ImGui::TextWrapped("Takes are moved back by the device's own buffers. Raise this when a "
                           "take still lands behind the beat.");
        ImGui::PopStyleColor();
    }

    void SettingsWindow::draw_look() const
    {
        ImGui::SeparatorText("Look");
        for (std::size_t index = 0; index < K_THEME_COUNT; ++index)
        {
            const auto kind = static_cast<ThemeKind>(index);
            if (index > 0)
            {
                ImGui::SameLine();
            }
            if (ImGui::RadioButton(palette_of(kind).name, theme() == kind))
            {
                set_theme(kind);
            }
        }
    }

    void SettingsWindow::draw_device()
    {
        ImGui::SeparatorText("Audio device");
        radio("System output, without an input", choice_.driver, std::string());
        for (const std::string& driver : drivers_)
        {
            radio(driver.c_str(), choice_.driver, driver);
        }
        if (choice_.driver.empty())
        {
            return;
        }
        ImGui::SeparatorText("Guitar input");
        radio("Left##input", choice_.input, ChannelSelection::Left);
        ImGui::SameLine();
        radio("Right##input", choice_.input, ChannelSelection::Right);
        ImGui::SeparatorText("Output");
        radio("Left##output", choice_.output, ChannelSelection::Left);
        ImGui::SameLine();
        radio("Right##output", choice_.output, ChannelSelection::Right);
        ImGui::SameLine();
        radio("Stereo##output", choice_.output, ChannelSelection::Stereo);
    }

    bool SettingsWindow::draw(bool& open, const std::string& problem)
    {
        if (!open)
        {
            return false;
        }
        const ImGuiViewport* viewport = ImGui::GetMainViewport();
        const ImVec2 centre(viewport->WorkPos.x + 0.5f * viewport->WorkSize.x,
                            viewport->WorkPos.y + 0.5f * viewport->WorkSize.y);
        ImGui::SetNextWindowPos(centre, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(ImVec2(28.0f * ImGui::GetFontSize(), 0.0f), ImGuiCond_Always);
        bool connect = false;
        // A border shows a choice that is not taken.
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
        if (ImGui::Begin("Settings", &open,
                         ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize |
                             ImGuiWindowFlags_NoSavedSettings))
        {
            draw_device();
            ImGui::Spacing();
            connect = ImGui::Button("Connect", ImVec2(-1.0f, 0.0f));
            if (!problem.empty())
            {
                ImGui::PushStyleColor(ImGuiCol_Text, to_imvec4(palette().refusal));
                ImGui::TextWrapped("%s", problem.c_str());
                ImGui::PopStyleColor();
            }
            draw_latency();
            draw_look();
        }
        ImGui::End();
        ImGui::PopStyleVar();
        return connect;
    }
} // namespace ui
