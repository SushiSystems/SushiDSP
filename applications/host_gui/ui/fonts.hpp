/**************************************************************************/
/* fonts.hpp                                                              */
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
 * @file fonts.hpp
 * @brief Declares the GUI's typefaces and the sizes they are baked at.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstdint>
#include <string>

#include <imgui.h>

namespace ui
{
    /// @brief Names the faces the GUI sets text in.
    enum class FontFace : std::uint8_t
    {
        Regular,  /**< Running text and values. */
        SemiBold, /**< Values that have to stand out. */
        Condensed /**< Names, captions and headings. */
    };

    /// @brief Bakes every face into ImGui's font atlas; the first one becomes ImGui's own font.
    /// Called outside a frame. A missing file is logged once and ImGui's built-in font stands in.
    /// @param directory The folder that holds the font files.
    /// @param scale How many pixels one design unit takes.
    void load_fonts(const std::string& directory, float scale);

    /// @brief Returns the baked font closest above a size, or the largest one.
    /// @param pixels The height the text will be drawn at.
    ImFont* font_for(FontFace face, float pixels);
} // namespace ui
