/**************************************************************************/
/* freeze_desk.hpp                                                        */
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
 * @file freeze_desk.hpp
 * @brief Declares the interface that freezes tracks.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

/// @brief Says how a track's clips are played.
enum class FreezeState : std::uint8_t
{
    Live,      ///< They run through the track's rig.
    Rendering, ///< They still do, while the rig is rendered into a file.
    Frozen     ///< The file is played, and the rig runs only for the guitar.
};

/// @brief Freezes tracks: it plays a file a track's rig was rendered into, so that the clips cost
/// no rig. GUI thread only.
class FreezeDesk
{
    public:
        virtual ~FreezeDesk() = default;

        /// @brief Reads how a track's clips are played.
        virtual FreezeState freeze_state(std::size_t track) const = 0;

        /// @brief Starts to render a track's rig into a file, which is played once it is there.
        /// @param error_out Receives why it was refused.
        /// @return True when the render runs.
        virtual bool freeze(std::size_t track, std::string& error_out) = 0;

        /// @brief Has a track's clips run through its rig again.
        virtual void thaw(std::size_t track) = 0;

        /// @brief Reads how far the running render is, 0 to 1.
        virtual float freeze_progress() const = 0;
};
