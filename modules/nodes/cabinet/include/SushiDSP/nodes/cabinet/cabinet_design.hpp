/**************************************************************************/
/* cabinet_design.hpp                                                     */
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
 * @file cabinet_design.hpp
 * @brief Holds the recipe of a cabinet: how it is built, its responses and how each is set.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include <SushiDSP/nodes/cabinet/cabinet_build.hpp>
#include <SushiDSP/nodes/cabinet/computed_microphone.hpp>

namespace SushiDSP
{
    /// @brief Holds one response of a cabinet and its settings: a file, or what a microphone hears
    /// of the computed cabinet. Every setting is at rest in a new one.
    struct CabinetResponse
    {
            /// @brief Holds the longest delay, in milliseconds.
            static constexpr float K_LONGEST_DELAY_MS = 20.0f;

            /// @brief Holds how far into the file a response may start, in milliseconds.
            static constexpr float K_LATEST_START_MS = 50.0f;

            /// @brief Holds the shortest and the longest piece of the file, in milliseconds.
            static constexpr float K_SHORTEST_MS = 2.0f, K_LONGEST_MS = 200.0f;

            /// @brief Holds the longest fade, in milliseconds.
            static constexpr float K_LONGEST_FADE_MS = 100.0f;

            std::string name;      ///< Names the response, such as its microphone.
            std::string file;      ///< Names the file: its place in the library, or its full path.
            std::string hash;      ///< Holds the hash of the file's sound; empty until it was read.
            float level_db = 0.0f; ///< Holds the level against the file's own.
            bool inverted = false; ///< Turns the polarity around.
            float delay_ms = 0.0f; ///< Holds the delay.
            float start_ms = 0.0f; ///< Holds where in the file the response starts.
            float length_ms = K_LONGEST_MS; ///< Holds how much of the file is played.
            float fade_ms = 5.0f;           ///< Holds the fade at the end of that.
            float low_cut_hz = 0.0f;        ///< Holds the low cut's corner; 0 for none.
            float high_cut_hz = 0.0f;       ///< Holds the high cut's corner; 0 for none.
            bool muted = false;             ///< Leaves the response out.
            bool soloed = false;            ///< Leaves out the responses that are not soloed.

            /// @brief Holds the microphone of a computed response. A file named beside it plays in
            /// its place, and the microphone is heard again when the file is taken away.
            std::optional<ComputedMicrophone> microphone;

            /// @brief Reports whether the response is computed and not read from a file.
            bool is_computed() const noexcept;
    };

    /// @brief Holds a cabinet as a person made it. Plain data; render_cabinet() makes it sound.
    struct CabinetDesign
    {
            /// @brief Holds how many responses a cabinet takes.
            static constexpr std::size_t K_MOST_RESPONSES = 8;

            std::string name;                       ///< Names the cabinet.
            std::string author;                     ///< Names who made it.
            std::string licence;                    ///< Holds what others may do with it.
            std::string notes;                      ///< Holds a sentence about it.
            std::string finish; ///< Names how the box is covered; empty for like its amplifier.
            std::optional<CabinetBuild> build;      ///< Holds how the computed cabinet is built.
            std::vector<CabinetResponse> responses; ///< Holds the responses in their order.
            float low_cut_hz = 0.0f;                ///< Holds the low cut of the sum; 0 for none.
            float high_cut_hz = 0.0f;               ///< Holds the high cut of the sum; 0 for none.
            float level_db = 0.0f;                  ///< Holds the level of the sum.
    };

    /// @brief Reports whether two responses are the same in every setting.
    bool operator==(const CabinetResponse& left, const CabinetResponse& right);

    /// @brief Reports whether two cabinets are the same in every setting.
    bool operator==(const CabinetDesign& left, const CabinetDesign& right);

    /// @brief Returns a cabinet with every setting inside its range and no more responses than it
    /// takes. A cabinet that is not built has no computed response.
    CabinetDesign within_limits(CabinetDesign design);

    /// @brief Returns the cabinet of one file with every setting at rest.
    CabinetDesign cabinet_of(const std::string& file);

    /// @brief Returns a response at rest that a microphone hears of the computed cabinet.
    CabinetResponse computed_response(const ComputedMicrophone& microphone);

    /// @brief Returns a new computed cabinet of a layout, heard by one microphone near a cone.
    CabinetDesign computed_cabinet(CabinetLayout layout);
} // namespace SushiDSP
