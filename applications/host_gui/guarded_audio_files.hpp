/**************************************************************************/
/* guarded_audio_files.hpp                                                */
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
 * @file guarded_audio_files.hpp
 * @brief Declares the audio files that stay off computers nobody chose.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <mutex>
#include <set>
#include <string>
#include <vector>

#include "audio_files.hpp"

namespace SushiDSP::host
{
    /// @brief Passes audio files on to another adapter, and leaves out those on a computer that
    /// allow() has not named. Windows signs in to a computer the moment a path to it is opened, so a
    /// preset or a project from a stranger must not choose one. Any thread.
    class GuardedAudioFiles final : public AudioFiles
    {
        public:
            /// @param files Holds the files; it outlives this adapter.
            explicit GuardedAudioFiles(AudioFiles& files);

            GuardedAudioFiles(const GuardedAudioFiles&) = delete;
            GuardedAudioFiles& operator=(const GuardedAudioFiles&) = delete;

            SushiDSP::Take read(const std::string& path) const override;
            SushiDSP::AudioFileWriterOpener writer_opener(SushiDSP::WavWriter::Format format) override;
            bool exists(const std::string& path) const override;
            std::vector<std::string> list(const std::string& folder) const override;
            std::string remove(const std::string& path) override;
            void allow(const std::string& path) override;
            bool allows(const std::string& path) const override;

        private:
            /// @brief Refuses a path that is not allowed.
            /// @throws std::runtime_error with refusal_of() the path.
            void check(const std::string& path) const;

            AudioFiles& files_;

            /// @brief Guards the computers.
            mutable std::mutex mutex_;

            /// @brief Holds the computers a person chose a path on, as computer_of() names them.
            std::set<std::string> computers_;
    };
} // namespace SushiDSP::host
