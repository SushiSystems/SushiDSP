/**************************************************************************/
/* settings_panel.cpp                                                     */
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
 * @file settings_panel.cpp
 * @brief Implements the settings of the window.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/settings_panel.hpp"

#include <cstddef>
#include <utility>

#include "ui/theme.hpp"

namespace ui
{
    SettingsPanel::SettingsPanel(std::vector<std::string> drivers, std::string path,
                                 SushiDSP::host::TextFiles& files)
        : memory_(std::move(path), files), window_(std::move(drivers), memory_.settings())
    {
        const std::string& saved_look = memory_.settings().look;
        for (std::size_t index = 0; index < K_THEME_COUNT; ++index)
        {
            const auto kind = static_cast<ThemeKind>(index);
            if (saved_look == palette_of(kind).name)
            {
                set_theme(kind);
            }
        }
        // Earlier settings files named the light look Hinoki.
        if (saved_look == "Hinoki")
        {
            set_theme(ThemeKind::Light);
        }
    }

    const HostSettings& SettingsPanel::settings() const noexcept
    {
        return memory_.settings();
    }

    bool& SettingsPanel::open() noexcept
    {
        return open_;
    }

    std::optional<DeviceChoice> SettingsPanel::take_first_device()
    {
        const bool asked = std::exchange(starting_, false) && settings().device.has_value();
        return asked ? std::optional<DeviceChoice>(window_.choice()) : std::nullopt;
    }

    std::optional<DeviceChoice> SettingsPanel::draw()
    {
        const bool asked = window_.draw(open_, problem_);
        return asked ? std::optional<DeviceChoice>(window_.choice()) : std::nullopt;
    }

    void SettingsPanel::accept(const DeviceChoice& device)
    {
        opened_ = device;
        problem_.clear();
        open_ = false;
    }

    void SettingsPanel::refuse(std::string problem)
    {
        problem_ = std::move(problem);
    }

    void SettingsPanel::keep(std::optional<std::uint32_t> count_in_bars)
    {
        HostSettings kept = settings();
        kept.look = palette_of(theme()).name;
        kept.extra_latency_ms = window_.extra_latency_ms();
        kept.count_in_bars = count_in_bars.value_or(kept.count_in_bars);
        if (opened_.has_value())
        {
            kept.device = opened_;
        }
        memory_.keep(kept);
    }
} // namespace ui
