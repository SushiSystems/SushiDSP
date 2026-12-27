/**************************************************************************/
/* response_library.hpp                                                   */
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
 * @file response_library.hpp
 * @brief Declares the reading of impulse responses and the search for one that moved.
 * @author Mustafa Garip
 */

#pragma once

#include <string>

#include <SushiDSP/nodes/cabinet/cabinet_design.hpp>
#include <SushiDSP/nodes/cabinet/cabinet_source.hpp>
#include <SushiDSP/session/gear_package/package_file.hpp>

#include "audio_files.hpp"

/// @brief Reads impulse responses and finds one by what it holds when its file is not where a
/// preset says. Control thread only.
class ResponseLibrary
{
    public:
        /// @brief Makes a library without a folder.
        /// @param files Reads the files; it outlives the library.
        explicit ResponseLibrary(const SushiDSP::host::AudioFiles& files);

        /// @brief Names the folder that is searched, with the folders under it.
        void set_folder(const std::string& folder);

        /// @brief Reads a file, its channels averaged, at the rate it is played at.
        /// @throws std::runtime_error when the file cannot be read or holds no channel.
        SushiDSP::CabinetSource read(const std::string& path, double sample_rate) const;

        /// @brief Reads a file as a package carries it, its channels averaged, at its own rate.
        /// @throws std::runtime_error when the file cannot be read or holds no channel.
        SushiDSP::PackagedSound sound(const std::string& path) const;

        /// @brief Names the place in the folder a sound from elsewhere is written to.
        std::string place_for(const std::string& name, const std::string& hash) const;

        /// @brief Finds the file a response means: the one it names when that holds the sound it
        /// was made with, one of the library's with that sound otherwise, or the one it names.
        /// @return The file's path, or "" when there is none.
        std::string find(const SushiDSP::CabinetResponse& response) const;

    private:
        /// @brief Reports whether a file can be read and holds a sound.
        bool holds(const std::string& path, const std::string& hash) const;

        const SushiDSP::host::AudioFiles& files_;
        std::string folder_;
};
