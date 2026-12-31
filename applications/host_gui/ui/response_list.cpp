/**************************************************************************/
/* response_list.cpp                                                      */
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
 * @file response_list.cpp
 * @brief Implements the list of a cabinet's responses.
 * @author Mustafa Garip
 */

#include "ui/response_list.hpp"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

#include <imgui.h>

#include "ui/drag_payload.hpp"
#include "ui/region.hpp"
#include "ui/theme.hpp"

namespace ui
{
    namespace
    {
        /// @brief Returns the gap between two rows that is nearest to a height.
        std::size_t gap_at(float y, std::size_t rows)
        {
            const float gap = std::round(y / K_RESPONSE_ROW_HEIGHT);
            return static_cast<std::size_t>(std::clamp(gap, 0.0f, static_cast<float>(rows)));
        }

        /// @brief Shows where a dragged response would go and puts it there when it is let go.
        /// @param area The part of the canvas a response is dropped on.
        /// @param is_over Tells whether the pointer is on the part of the list that is seen.
        /// @return True when the order changed.
        bool take_response(const Canvas& canvas, const Rect& area, bool is_over,
                           SushiDSP::CabinetDesign& design)
        {
            const std::optional<std::size_t> held =
                read_payload<std::size_t>(ImGui::GetDragDropPayload(), K_RESPONSE_PAYLOAD);
            if (!held.has_value() || !is_over)
            {
                return false;
            }
            const Vec2 pointer = canvas.from_screen(ImGui::GetIO().MousePos);
            const std::size_t gap = gap_at(pointer.y, design.responses.size());
            const float y = K_RESPONSE_ROW_HEIGHT * static_cast<float>(gap);
            canvas.fill({area.x + 4.0f, std::max(0.0f, y - 2.0f), area.w - 8.0f, 3.0f},
                        palette().accent, 1.5f);
            std::optional<std::size_t> dropped;
            take_payload(canvas, "order", area, true, {K_RESPONSE_PAYLOAD},
                         [&dropped](const ImGuiPayload& payload)
                         {
                             dropped = read_payload<std::size_t>(&payload, K_RESPONSE_PAYLOAD);
                         });
            return dropped.has_value() && move_response(design, *dropped, gap);
        }

        /// @brief Carries out what was asked of one response.
        ListEdit carry_out(ResponseAction action, std::size_t response,
                           SushiDSP::CabinetDesign& design)
        {
            std::vector<SushiDSP::CabinetResponse>& responses = design.responses;
            const auto place = responses.begin() + static_cast<std::ptrdiff_t>(response);
            switch (action)
            {
            case ResponseAction::None:
                break;
            case ResponseAction::MoveUp:
                return {response > 0 && move_response(design, response, response - 1), {}};
            case ResponseAction::MoveDown:
                return {move_response(design, response, response + 2), {}};
            case ResponseAction::Copy:
                if (takes_response(design))
                {
                    responses.insert(place + 1, SushiDSP::CabinetResponse(*place));
                    return {true, {}};
                }
                break;
            case ResponseAction::Replace:
                return {false, response};
            case ResponseAction::Remove:
                responses.erase(place);
                return {true, {}};
            }
            return {};
        }
    } // namespace

    bool takes_response(const SushiDSP::CabinetDesign& design) noexcept
    {
        return design.responses.size() < SushiDSP::CabinetDesign::K_MOST_RESPONSES;
    }

    bool move_response(SushiDSP::CabinetDesign& design, std::size_t response, std::size_t gap)
    {
        const std::size_t count = design.responses.size();
        // The gaps before and after a response are the place it has.
        if (response >= count || gap > count || gap == response || gap == response + 1)
        {
            return false;
        }
        const auto at = [&design](std::size_t place)
        {
            return design.responses.begin() + static_cast<std::ptrdiff_t>(place);
        };
        if (gap < response)
        {
            std::rotate(at(gap), at(response), at(response + 1));
        }
        else
        {
            std::rotate(at(response), at(response + 1), at(gap));
        }
        return true;
    }

    ListEdit draw_response_list(const Canvas& canvas, const Rect& rect, CabinetDesk& desk,
                                SushiDSP::CabinetDesign& design)
    {
        if (design.responses.empty())
        {
            canvas.text({rect.x + 0.5f * rect.w, rect.y + 0.5f * rect.h},
                        "Raw: the amplifier plays straight through. Add a response to hear a "
                        "cabinet.",
                        {FontFace::Regular, 15.0f, palette().dim, Align::Centre});
            return {};
        }
        const std::vector<std::size_t> missing = desk.missing_responses(design);
        const std::size_t speakers = design.build.has_value() ? design.build->speakers.size() : 0u;
        const float height = K_RESPONSE_ROW_HEIGHT * static_cast<float>(design.responses.size());
        const float width = rect.w - 16.0f;
        const Region rows(canvas, "responses", rect, {0.0f, height});
        bool changed = false;
        std::pair<ResponseAction, std::size_t> asked{ResponseAction::None, 0};
        for (std::size_t index = 0; index < design.responses.size(); ++index)
        {
            const bool lost = std::find(missing.begin(), missing.end(), index) != missing.end();
            const Canvas row =
                rows.canvas().moved({0.0f, K_RESPONSE_ROW_HEIGHT * static_cast<float>(index)});
            const RowEdit edit =
                draw_response_row(row, width, index, lost, speakers, design.responses[index]);
            changed = changed || edit.changed;
            if (edit.action != ResponseAction::None)
            {
                asked = {edit.action, index};
            }
        }
        ListEdit edit = carry_out(asked.first, asked.second, design);
        const Rect area{0.0f, 0.0f, width, std::max(height, rect.h)};
        const bool is_over = rect.holds(canvas.from_screen(ImGui::GetIO().MousePos));
        edit.changed =
            take_response(rows.canvas(), area, is_over, design) || edit.changed || changed;
        return edit;
    }
} // namespace ui
