/**************************************************************************/
/* fonts.cpp                                                              */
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
 * @file fonts.cpp
 * @brief Implements the baking and the choice of the GUI's fonts.
 * @author Mustafa Garip & Sushi Systems
 */

#include "ui/fonts.hpp"

#include <algorithm>
#include <cstddef>
#include <fstream>
#include <vector>

#include <SushiDSP/foundation/log/log.hpp>

#include "host_gui_log_category.hpp"

namespace ui
{
    namespace
    {
        /// @brief Holds one size to bake.
        struct Bake
        {
                FontFace face;    ///< Holds the face.
                const char* file; ///< Holds its file in the font folder.
                float units;      ///< Holds the height, in design units.
        };

        /// @brief Lists every size the GUI bakes; the first is ImGui's own font.
        constexpr Bake K_BAKES[] = {
            {FontFace::Regular, "Barlow-Regular.ttf", 15.5f},
            {FontFace::Regular, "Barlow-Regular.ttf", 13.0f},
            {FontFace::SemiBold, "Barlow-SemiBold.ttf", 15.5f},
            {FontFace::Condensed, "BarlowCondensed-SemiBold.ttf", 14.0f},
            {FontFace::Condensed, "BarlowCondensed-SemiBold.ttf", 17.0f},
            {FontFace::Condensed, "BarlowCondensed-SemiBold.ttf", 23.0f},
            {FontFace::Condensed, "BarlowCondensed-SemiBold.ttf", 34.0f},
            {FontFace::Condensed, "BarlowCondensed-SemiBold.ttf", 78.0f}};

        /// @brief Lists the letters that are baked: Latin with its accents, and the punctuation
        /// that names of files carry.
        constexpr ImWchar K_LETTERS[] = {0x0020, 0x00FF, 0x0100, 0x017F, 0x2010, 0x2026, 0};

        /// @brief Holds one baked font.
        struct Baked
        {
                FontFace face; ///< Holds the face.
                float pixels;  ///< Holds the height it was baked at.
                ImFont* font;  ///< Holds the font; the atlas owns it.
        };

        /// @brief Returns the fonts of the last bake.
        std::vector<Baked>& baked_fonts()
        {
            static std::vector<Baked> fonts;
            return fonts;
        }
    } // namespace

    void load_fonts(const std::string& directory, float scale)
    {
        ImFontAtlas& atlas = *ImGui::GetIO().Fonts;
        atlas.Clear();
        std::vector<Baked>& fonts = baked_fonts();
        fonts.clear();
        for (const Bake& bake : K_BAKES)
        {
            const std::string path = directory + "/" + bake.file;
            if (!std::ifstream(path, std::ios::binary).good())
            {
                SD_LOG_WARN(K_HOST_GUI_LOG_CATEGORY,
                            "no font at '{}'; the window uses the built-in font", path);
                fonts.clear();
                atlas.Clear();
                atlas.AddFontDefault();
                break;
            }
            const float pixels = std::max(8.0f, static_cast<float>(static_cast<int>(
                                                    bake.units * scale + 0.5f)));
            fonts.push_back({bake.face, pixels,
                             atlas.AddFontFromFileTTF(path.c_str(), pixels, nullptr, K_LETTERS)});
        }
        atlas.Build();
    }

    ImFont* font_for(FontFace face, float pixels)
    {
        const Baked* chosen = nullptr;
        for (const Baked& candidate : baked_fonts())
        {
            if (candidate.face != face)
            {
                continue;
            }
            // A size a little under the wanted one still draws sharper than a much larger one.
            const bool enough = candidate.pixels >= 0.94f * pixels;
            const bool chosen_enough = chosen != nullptr && chosen->pixels >= 0.94f * pixels;
            if (chosen == nullptr ||
                (enough ? !chosen_enough || candidate.pixels < chosen->pixels
                        : !chosen_enough && candidate.pixels > chosen->pixels))
            {
                chosen = &candidate;
            }
        }
        return chosen != nullptr ? chosen->font : ImGui::GetIO().Fonts->Fonts[0];
    }
} // namespace ui
