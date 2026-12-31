/**************************************************************************/
/* open_back.hpp                                                          */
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
 * @file open_back.hpp
 * @brief Declares what leaves a cabinet through its open back.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <SushiDSP/nodes/room/band_response.hpp>
#include <SushiDSP/nodes/room/cabinet_geometry.hpp>

namespace SushiDSP::room
{
    /// @brief Describes the sound that leaves through the back, over what leaves the front. It
    /// starts with the opposite polarity. Control thread.
    /// @see modules/nodes/room/README.md, "The open back"
    class OpenBack
    {
        public:
            /// @brief Fits the back to a cabinet.
            explicit OpenBack(const CabinetGeometry& geometry) noexcept;

            /// @brief Reports whether the cabinet has an opening.
            bool is_open() const noexcept;

            /// @brief Returns the pressure of the back over that of the front at one frequency;
            /// zero for a closed box.
            double strength(double frequency_hz) const noexcept;

            /// @brief Returns the strength at each band centre.
            BandResponse strengths() const noexcept;

            /// @brief Returns how much further the sound of the back runs to a point far in front
            /// of the cabinet, in metres.
            double detour_m() const noexcept;

        private:
            /// @brief Stores the open share of the back.
            double opening_;

            /// @brief Stores the frequency the box and its opening resonate at, in hertz.
            double resonance_hz_ = 0.0;

            /// @brief Stores the way round the box, in metres.
            double detour_m_;
    };
} // namespace SushiDSP::room
