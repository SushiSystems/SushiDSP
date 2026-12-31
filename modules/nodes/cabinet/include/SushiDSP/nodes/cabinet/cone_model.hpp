/**************************************************************************/
/* cone_model.hpp                                                         */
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
 * @file cone_model.hpp
 * @brief Declares a loudspeaker's cone as a thin shell that bends.
 * @author Mustafa Garip
 */

#pragma once

#include <array>
#include <complex>
#include <cstddef>
#include <vector>

#include <SushiDSP/nodes/cabinet/speaker_model.hpp>

namespace SushiDSP
{
    /// @brief Holds one ring of a cone.
    struct ConeRing
    {
            double radius_m; ///< Holds the ring's radius.
            double front_m; ///< Holds how far in front of the baffle it stands; negative behind it.
            double area_m2; ///< Holds the area it moves, seen from the front.
    };

    /// @brief Holds how a cone moves at one frequency, as speeds along its axis.
    struct ConeMotion
    {
            std::vector<std::complex<double>> by_force;    ///< Holds each ring's speed for 1 N on
                                                           ///< the coil.
            std::vector<std::complex<double>> by_pressure; ///< Holds each ring's speed for 1 Pa
                                                           ///< pushing from behind.
    };

    /// @brief Solves a dust cap and a paper cone as conical shell elements that stretch and bend,
    /// with the coil at the neck, the suspension at the neck and the rim and the air in front.
    /// Control thread only.
    /// @see docs/design/SUSHIDSP/COMPUTED_CABINETS.md
    class ConeModel
    {
        public:
            /// @brief Cuts the cone of a speaker into elements.
            explicit ConeModel(const SpeakerModel& speaker);

            /// @brief Solves the cone at one frequency.
            ConeMotion move(double hz) const;

            /// @brief Returns the rings from the middle to the rim.
            const std::vector<ConeRing>& rings() const noexcept;

            /// @brief Returns the speaker the cone belongs to.
            const SpeakerModel& speaker() const noexcept;

            /// @brief Returns the ring the voice coil drives.
            static std::size_t neck() noexcept;

            /// @brief Returns the paper's thickness, which the moving mass leaves for it.
            double thickness_m() const noexcept;

        private:
            using Block = std::array<double, 9>;

            /// @brief Lays the rings out along the cap and the cone.
            void place_rings();

            /// @brief Adds up the elements' stiffness and mass.
            void assemble();

            SpeakerModel speaker_;
            std::vector<ConeRing> rings_;
            double thickness_m_ = 0.0;
            std::vector<Block> stiffness_;        ///< Holds each ring's own block.
            std::vector<Block> mass_;             ///< Holds each ring's own block.
            std::vector<Block> stiffness_beside_; ///< Holds the block to the next ring.
            std::vector<Block> mass_beside_;      ///< Holds the block to the next ring.
    };
} // namespace SushiDSP
