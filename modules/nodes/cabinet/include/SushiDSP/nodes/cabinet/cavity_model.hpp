/**************************************************************************/
/* cavity_model.hpp                                                       */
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
 * @file cavity_model.hpp
 * @brief Declares the air inside a cabinet, behind a plate or open to the room.
 * @author Mustafa Garip
 */

#pragma once

#include <complex>
#include <cstddef>
#include <vector>

#include <SushiDSP/nodes/cabinet/cabinet_build.hpp>

namespace SushiDSP
{
    /// @brief Holds one cone that pushes into the box.
    struct CavityPiston
    {
            SpeakerPlace place; ///< Holds where it stands.
            double radius_m;    ///< Holds its radius.
    };

    /// @brief Holds one patch of the opening in the back, seen from the baffle's centre.
    struct BackPatch
    {
            double left_m;   ///< Holds the way of its centre to the left.
            double up_m;     ///< Holds the way of its centre up.
            double width_m;  ///< Holds its width.
            double height_m; ///< Holds its height.
    };

    /// @brief Holds what the air inside does at one frequency. Matrices are laid out row by row.
    struct CavityResponse
    {
            std::vector<std::complex<double>> pressure; ///< Holds the pressure behind each cone
                                                        ///< for the flow each one pushes in.
            std::vector<std::complex<double>> opening; ///< Holds the flow out of each patch for the
                                                       ///< flow each cone pushes in.
    };

    /// @brief Solves a box as a duct from the baffle to the back with its cross modes. A closed
    /// back is a hard wall; an open one is a grid of patches that move with the air and radiate.
    /// Control thread only.
    /// @see docs/design/SUSHIDSP/COMPUTED_CABINETS.md
    class CavityModel
    {
        public:
            /// @brief Fits the air to a build and the cones that push into it.
            CavityModel(const CabinetBuild& build, const std::vector<CavityPiston>& pistons);

            /// @brief Solves the air at one frequency.
            CavityResponse respond(double hz) const;

            /// @brief Returns the patches of the opening; none in a closed box.
            const std::vector<BackPatch>& patches() const noexcept;

            /// @brief Returns the volume of the air, in cubic metres.
            double volume_m3() const noexcept;

        private:
            /// @brief Holds one pattern the pressure takes across the box.
            struct CrossMode
            {
                    double across; ///< Holds the wavenumber across the width.
                    double upward; ///< Holds the wavenumber across the height.
                    double weight; ///< Holds its norm over the box's area.
            };

            /// @brief Cuts the opening into patches.
            void place_patches(double opening);

            /// @brief Lists the cross modes a patch can tell apart.
            void place_modes();

            /// @brief Returns how strongly a mode takes part at a point, smeared over a disc.
            double share_at(const CrossMode& mode, const CavityPiston& piston) const noexcept;

            /// @brief Returns how strongly a mode takes part over a patch.
            double share_at(const CrossMode& mode, const BackPatch& patch) const noexcept;

            /// @brief Adds up the modes between two sets of places.
            std::vector<std::complex<double>>
            couple(const std::vector<double>& rows, const std::vector<double>& columns,
                   const std::vector<std::complex<double>>& strengths) const;

            /// @brief Returns the pressure of the air outside on each patch for the flow of each.
            std::vector<std::complex<double>> outside(double hz) const;

            double width_;
            double height_;
            double depth_;
            double loss_;
            std::size_t patch_columns_ = 0;
            std::vector<BackPatch> patches_;
            std::vector<CrossMode> modes_;
            std::vector<double> piston_shares_; ///< Holds each cone's share in each mode.
            std::vector<double> patch_shares_;  ///< Holds each patch's share in each mode.
    };
} // namespace SushiDSP
