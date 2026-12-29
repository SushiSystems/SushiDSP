/**************************************************************************/
/* field_frame.cpp                                                        */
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
 * @file field_frame.cpp
 * @brief Implements the frame that fits an ImGui field into a canvas.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/field_frame.hpp"

#include <algorithm>

#include <imgui.h>

#include "ui/fonts.hpp"

namespace ui
{
    FieldFrame::FieldFrame(const Canvas& canvas, const Rect& rect, float text_size)
    {
        const float scale = canvas.scale();
        ImFont* const font = font_for(FontFace::Regular, text_size * scale);
        ImGui::PushFont(font, font->LegacySize);
        const float padding = 0.5f * (rect.h * scale - ImGui::GetTextLineHeight());
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                            ImVec2(7.0f * scale, std::max(0.0f, padding)));
        ImGui::SetCursorScreenPos(canvas.at({rect.x, rect.y}));
        ImGui::SetNextItemWidth(rect.w * scale);
    }

    FieldFrame::~FieldFrame()
    {
        ImGui::PopStyleVar();
        ImGui::PopFont();
    }
} // namespace ui
