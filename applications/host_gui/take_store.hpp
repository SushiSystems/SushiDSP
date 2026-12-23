/**************************************************************************/
/* take_store.hpp                                                         */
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
 * @file take_store.hpp
 * @brief Declares the takes the clips of a session play, by their files.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <set>
#include <string>

#include <SushiDSP/nodes/capture/take.hpp>
#include <SushiDSP/nodes/capture/take_library.hpp>

#include "take_reader.hpp"
#include "wave_peaks.hpp"

/// @brief Says how far a file is.
enum class TakeState : std::uint8_t
{
    Reading, ///< It is being read; its clips are silent until then.
    Ready,   ///< It is in memory.
    Missing  ///< It could not be read; its clips stay and are silent.
};

/// @brief Holds what is known of a file.
struct StoredTake
{
        TakeState state = TakeState::Reading;    ///< Holds how far it is.
        const SushiDSP::Take* take = nullptr;    ///< Holds its sound once it is ready.
        std::shared_ptr<const WavePeaks> peaks;  ///< Holds its picture once it is ready.
        std::string problem;                     ///< Holds why it is missing, or "".

        /// @brief Counts its frames; 0 until it is ready.
        std::uint64_t frames() const noexcept
        {
            return take != nullptr ? static_cast<std::uint64_t>(take->frames()) : 0;
        }
};

/// @brief Holds one take per file, however many clips play it, and keeps each alive until
/// keep_only() lets it go. GUI thread only.
class TakeStore
{
    public:
        /// @param reader Reads the files.
        /// @param library Owns the takes; it outlives the store.
        TakeStore(std::unique_ptr<TakeReader> reader, SushiDSP::TakeLibrary& library);

        ~TakeStore();
        TakeStore(const TakeStore&) = delete;
        TakeStore& operator=(const TakeStore&) = delete;
        TakeStore(TakeStore&&) = delete;
        TakeStore& operator=(TakeStore&&) = delete;

        /// @brief Returns what is known of a file and has it read the first time it is named.
        const StoredTake& need(const std::string& path);

        /// @brief Returns what is known of a file without having it read; nullptr for nothing.
        const StoredTake* find(const std::string& path) const;

        /// @brief Takes in the files read since the last call.
        /// @return True when a file came in.
        bool poll();

        /// @brief Lets every file go that is not among some.
        void keep_only(const std::set<std::string>& paths);

    private:
        std::unique_ptr<TakeReader> reader_;
        SushiDSP::TakeLibrary& library_;
        std::map<std::string, StoredTake> takes_;
};
