/**************************************************************************/
/* audio_formats.hpp                                                      */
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
 * @file audio_formats.hpp
 * @brief Declares the kinds of audio file a track takes, one row a kind.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <string>
#include <vector>

#include "mp3_decoder.hpp"

namespace SushiDSP::host
{
    /// @brief Holds one kind of audio file a track takes.
    struct AudioFormat
    {
            const char* extension; ///< Holds the extension in small letters, with its dot.

            /// @brief Decodes a file, or is nullptr for a kind the tracks read as it is.
            DecodedAudio (*decode)(const std::string& path);
    };

    /// @brief Finds the kind of a file by its extension, whatever its case.
    /// @return The kind, or nullptr for a file no track takes.
    const AudioFormat* audio_format_of(const std::string& path);

    /// @brief Lists the extensions of every kind.
    std::vector<std::string> audio_extensions();
} // namespace SushiDSP::host
