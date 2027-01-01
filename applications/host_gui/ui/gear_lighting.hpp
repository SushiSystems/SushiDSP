/**************************************************************************/
/* gear_lighting.hpp                                                      */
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
 * @file gear_lighting.hpp
 * @brief Separates material albedos from the light and shadow casts of a theme.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include "ui/geometry.hpp"

namespace ui
{
    /// @brief Holds the light and shadow casts derived from a theme's surfaces.
    struct ThemeLight
    {
            Color key;    ///< Holds the peak-normalised key light cast.
            Color shadow; ///< Holds the shadow tint cast into crevices and unlit faces.
    };

    /// @brief Returns the WCAG 2.1 relative luminance of an sRGB colour (0 to 1).
    double relative_luminance(Color color) noexcept;

    /// @brief Returns the WCAG 2.1 contrast ratio between two colours (1 to 21).
    double contrast_ratio(Color first, Color second) noexcept;

    /// @brief Picks whichever candidate ink achieves higher WCAG contrast on a filled face.
    /// @param face The background colour being drawn on.
    /// @param dark The dark ink candidate.
    /// @param light The light ink candidate.
    Color contrast_ink(Color face, Color dark, Color light) noexcept;

    /// @brief Derives a theme's lighting casts from its background and primary ink.
    /// @param background The theme's base surface.
    /// @param ink The theme's primary text colour.
    ThemeLight light_from_theme(Color background, Color ink) noexcept;

    /// @brief Tints a white-light material albedo with the theme's key light, keeping its alpha.
    /// @param albedo The material colour under neutral white light.
    /// @param light The theme's lighting casts.
    Color tint_albedo(Color albedo, const ThemeLight& light) noexcept;

    /// @brief Lights a material albedo and blends it toward the theme's shadow tint.
    /// @param albedo The material colour under neutral white light.
    /// @param light The theme's lighting casts.
    /// @param brightness Factor from 0 (shadow) to 1 (fully lit).
    Color shade_albedo(Color albedo, const ThemeLight& light, float brightness) noexcept;
} // namespace ui
