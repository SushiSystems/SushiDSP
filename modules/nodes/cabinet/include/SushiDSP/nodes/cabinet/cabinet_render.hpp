/**************************************************************************/
/* cabinet_render.hpp                                                     */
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
 * @file cabinet_render.hpp
 * @brief Declares the sum of a cabinet's responses as one response.
 * @author Mustafa Garip
 */

#pragma once

#include <vector>

#include <SushiDSP/foundation/io/ir.hpp>
#include <SushiDSP/nodes/cabinet/cabinet_design.hpp>
#include <SushiDSP/nodes/cabinet/cabinet_source.hpp>

namespace SushiDSP
{
    /// @brief Holds the sounds of a cabinet's responses in their order; null for a missing file.
    using CabinetSources = std::vector<const CabinetSource*>;

    /// @brief Cuts one response out of its file, fades, levels and filters it. Its delay, level and
    /// polarity are left out.
    std::vector<float> shape_response(const CabinetResponse& response, const CabinetSource& source);

    /// @brief Adds up a cabinet's responses with every setting applied. Control thread only.
    /// @param sources One entry per response.
    /// @param sample_rate The rate of the sources and of the result.
    /// @return The sum, no longer than a cabinet plays. A cabinet without a readable file passes
    /// the sound on, and one whose responses are all muted is silent.
    Ir render_cabinet(const CabinetDesign& design, const CabinetSources& sources,
                      double sample_rate);
} // namespace SushiDSP
