/**************************************************************************/
/* cabinet_motion.hpp                                                     */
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
 * @file cabinet_motion.hpp
 * @brief Declares how a whole cabinet moves when it is driven.
 * @author Mustafa Garip
 */

#pragma once

#include <complex>
#include <cstddef>
#include <vector>

#include <SushiDSP/nodes/cabinet/cabinet_build.hpp>
#include <SushiDSP/nodes/cabinet/cavity_model.hpp>
#include <SushiDSP/nodes/cabinet/cone_model.hpp>

namespace SushiDSP
{
    /// @brief Holds the rate computed responses are made at.
    inline constexpr double K_COMPUTED_RATE = 48000.0;

    /// @brief Holds how many samples a computed response is made of.
    inline constexpr std::size_t K_COMPUTED_LENGTH = 8192;

    /// @brief Holds the air one speaker moves.
    struct SpeakerFlow
    {
            SpeakerPlace place;          ///< Holds where the speaker stands.
            std::vector<ConeRing> rings; ///< Holds the rings that move, two of the cone's in each.
            std::vector<std::complex<double>> flows;    ///< Holds the flow of each ring for 1 V,
                                                        ///< frequency by frequency.
            std::vector<std::complex<double>> currents; ///< Holds the coil's current for 1 V.
    };

    /// @brief Holds everything that moves air in a cabinet with 1 V on every speaker.
    struct CabinetMotion
    {
            std::vector<SpeakerFlow> speakers;             ///< Holds the computed speakers.
            std::vector<BackPatch> patches;                ///< Holds the patches of the open back.
            std::vector<std::complex<double>> patch_flows; ///< Holds the flow out of each patch,
                                                           ///< frequency by frequency.
    };

    /// @brief Lists the frequencies a cabinet is solved at, as whole steps of the rate over the
    /// length.
    const std::vector<std::size_t>& solved_bins();

    /// @brief Returns the frequency of a step.
    double bin_frequency(std::size_t bin) noexcept;

    /// @brief Solves the coils, the cones, the air inside and the open back as one system at every
    /// listed frequency. Control thread only.
    /// @param cones The cone of each place; nullptr for a place that is a rigid plate.
    CabinetMotion solve_cabinet(const CabinetBuild& build,
                                const std::vector<const ConeModel*>& cones);
} // namespace SushiDSP
