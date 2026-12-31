/**************************************************************************/
/* cabinet_build.hpp                                                      */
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
 * @file cabinet_build.hpp
 * @brief Holds how a computed cabinet is built: its box, its back and its loudspeakers.
 * @author Mustafa Garip
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace SushiDSP
{
    /// @brief Names how the loudspeakers stand on the baffle.
    enum class CabinetLayout : std::uint8_t
    {
        OneByTwelve,        /**< One 12 inch speaker. */
        TwoByTwelve,        /**< Two 12 inch speakers side by side. */
        TwoByTwelveUpright, /**< Two 12 inch speakers one above the other. */
        FourByTwelve,       /**< Four 12 inch speakers in a square. */
        OneByTen,           /**< One 10 inch speaker. */
        TwoByTen,           /**< Two 10 inch speakers side by side. */
        FourByTen           /**< Four 10 inch speakers in a square. */
    };

    /// @brief Counts the layouts.
    inline constexpr std::size_t K_CABINET_LAYOUT_COUNT = 7;

    /// @brief Holds what a layout fixes, and the box a new cabinet of it starts with.
    struct CabinetLayoutFigures
    {
            CabinetLayout layout; ///< Names the layout.
            const char* key;      ///< Names the layout in a file.
            const char* name;     ///< Names the layout on screen.
            std::size_t columns;  ///< Counts the speakers side by side.
            std::size_t rows;     ///< Counts the speakers one above the other.
            int inches;           ///< Holds the speakers' nominal size.
            float spacing_m;      ///< Holds the least distance between two neighbours' centres.
            float width_m;        ///< Holds the width a new box has.
            float height_m;       ///< Holds the height a new box has.
            float depth_m;        ///< Holds the depth a new box has.
            const char* speaker;  ///< Names the speaker a new box holds.
    };

    /// @brief Lists the layouts in the order of the enumeration.
    const std::array<CabinetLayoutFigures, K_CABINET_LAYOUT_COUNT>& cabinet_layouts() noexcept;

    /// @brief Returns what one layout fixes.
    const CabinetLayoutFigures& layout_figures(CabinetLayout layout) noexcept;

    /// @brief Holds one place on the baffle. A file, when one is named, plays instead of the
    /// model.
    struct CabinetSpeaker
    {
            std::string model; ///< Names the computed speaker.
            std::string file;  ///< Names an impulse response of a speaker; empty for none.
            std::string hash;  ///< Holds the hash of the file's sound; empty until it was read.
    };

    /// @brief Holds a cabinet as a carpenter would describe it. Every length is the outside's.
    struct CabinetBuild
    {
            /// @brief Holds the smallest and the largest box, in metres.
            static constexpr float K_SMALLEST_M = 0.20f, K_LARGEST_M = 1.20f;

            /// @brief Holds the shallowest and the deepest box, in metres.
            static constexpr float K_SHALLOWEST_M = 0.15f, K_DEEPEST_M = 0.60f;

            /// @brief Holds the least and the greatest distance between two speakers' centres, in
            /// metres.
            static constexpr float K_CLOSEST_M = 0.27f, K_WIDEST_M = 0.90f;

            /// @brief Holds the thickness of the panels, in metres.
            static constexpr float K_WALL_M = 0.018f;

            /// @brief Holds the most power a full-scale sine may stand for, in watts.
            static constexpr float K_MOST_WATTS = 200.0f;

            CabinetLayout layout = CabinetLayout::FourByTwelve; ///< Holds the layout.
            float width_m = 0.75f;                              ///< Holds the width.
            float height_m = 0.75f;                             ///< Holds the height.
            float depth_m = 0.36f;                              ///< Holds the depth.
            float spacing_m = 0.30f;   ///< Holds the distance between two neighbours' centres.
            float back_opening = 0.0f; ///< Holds the open share of the back; 0 is a closed box.
            float lining = 0.0f;       ///< Holds how much wadding lines the walls, 0 to 1.
            float power_watts = 0.0f;  ///< Holds the power of a full-scale sine; 0 keeps the
                                       ///< speakers linear.
            std::vector<CabinetSpeaker> speakers; ///< Holds one speaker per place.
    };

    /// @brief Holds where a speaker's centre stands on the baffle, from the baffle's own centre.
    struct SpeakerPlace
    {
            double left_m; ///< Holds the way to the cabinet's left.
            double up_m;   ///< Holds the way up.
    };

    /// @brief Reports whether two places hold the same speaker.
    bool operator==(const CabinetSpeaker& left, const CabinetSpeaker& right);

    /// @brief Reports whether two cabinets are built the same.
    bool operator==(const CabinetBuild& left, const CabinetBuild& right);

    /// @brief Returns a new cabinet of a layout, closed and with its usual speakers.
    CabinetBuild build_of(CabinetLayout layout);

    /// @brief Returns a new box of another layout with the back, the wadding, the power and the
    /// speakers of a build.
    CabinetBuild with_layout(const CabinetBuild& build, CabinetLayout layout);

    /// @brief Returns a build with every measure inside its range, a box its speakers fit in,
    /// speakers no farther apart than that box allows and one known speaker per place.
    CabinetBuild within_limits(CabinetBuild build);

    /// @brief Returns where one speaker of a build stands. Speakers are numbered row by row from
    /// the lower right.
    SpeakerPlace speaker_place(const CabinetBuild& build, std::size_t speaker) noexcept;
} // namespace SushiDSP
