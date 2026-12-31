/**************************************************************************/
/* guarded_audio_files.cpp                                                */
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
 * @file guarded_audio_files.cpp
 * @brief Implements the audio files that stay off computers nobody chose.
 * @author Mustafa Garip & Sushi Systems
 */

#include "guarded_audio_files.hpp"

#include <cstdint>
#include <stdexcept>

#include "network_path.hpp"

namespace SushiDSP::host
{
    namespace
    {
        /// @brief Says why a path is not opened.
        std::string refusal_of(const std::string& path)
        {
            return "'" + path +
                   "' is on another computer and was not chosen here; choose a file there to allow it";
        }
    } // namespace

    GuardedAudioFiles::GuardedAudioFiles(AudioFiles& files) : files_(files)
    {
    }

    SushiDSP::Take GuardedAudioFiles::read(const std::string& path) const
    {
        check(path);
        return files_.read(path);
    }

    SushiDSP::AudioFileWriterOpener
    GuardedAudioFiles::writer_opener(SushiDSP::WavWriter::Format format)
    {
        return [this, open = files_.writer_opener(format)](
                   const std::string& path, double sample_rate, std::uint32_t channels)
        {
            check(path);
            return open(path, sample_rate, channels);
        };
    }

    bool GuardedAudioFiles::exists(const std::string& path) const
    {
        return allows(path) && files_.exists(path);
    }

    std::vector<std::string> GuardedAudioFiles::list(const std::string& folder) const
    {
        return allows(folder) ? files_.list(folder) : std::vector<std::string>();
    }

    std::string GuardedAudioFiles::remove(const std::string& path)
    {
        return allows(path) ? files_.remove(path) : refusal_of(path);
    }

    void GuardedAudioFiles::allow(const std::string& path)
    {
        const std::string computer = computer_of(path);
        if (!computer.empty() && computer != K_NO_COMPUTER)
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            computers_.insert(computer);
        }
    }

    bool GuardedAudioFiles::allows(const std::string& path) const
    {
        const std::string computer = computer_of(path);
        if (computer.empty())
        {
            return true;
        }
        const std::lock_guard<std::mutex> lock(mutex_);
        return computers_.count(computer) != 0u;
    }

    void GuardedAudioFiles::check(const std::string& path) const
    {
        if (!allows(path))
        {
            throw std::runtime_error(refusal_of(path));
        }
    }

    AudioFiles& disk_audio_files()
    {
        static DiskAudioFiles disk;
        static GuardedAudioFiles files(disk);
        return files;
    }
} // namespace SushiDSP::host
