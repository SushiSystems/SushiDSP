/**************************************************************************/
/* audio_formats.cpp                                                      */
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
 * @file audio_formats.cpp
 * @brief Lists the kinds of audio file a track takes.
 * @author Mustafa Garip & Sushi Systems
 */

#include "audio_formats.hpp"

#include "file_name.hpp"

namespace SushiDSP::host
{
    namespace
    {
        /// @brief Lists the kinds in the order a file window names them.
        constexpr AudioFormat K_FORMATS[] = {{".wav", nullptr}, {".mp3", decode_mp3}};
    } // namespace

    const AudioFormat* audio_format_of(const std::string& path)
    {
        for (const AudioFormat& format : K_FORMATS)
        {
            if (has_extension(path, format.extension))
            {
                return &format;
            }
        }
        return nullptr;
    }

    std::vector<std::string> audio_extensions()
    {
        std::vector<std::string> extensions;
        for (const AudioFormat& format : K_FORMATS)
        {
            extensions.emplace_back(format.extension);
        }
        return extensions;
    }
} // namespace SushiDSP::host
