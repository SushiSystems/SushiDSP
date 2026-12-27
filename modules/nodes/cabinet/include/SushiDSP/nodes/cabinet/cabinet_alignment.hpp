/**************************************************************************/
/* cabinet_alignment.hpp                                                  */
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
 * @file cabinet_alignment.hpp
 * @brief Declares the search for the delay and the polarity that bring responses into step.
 * @author Mustafa Garip
 */

#pragma once

#include <SushiDSP/nodes/cabinet/cabinet_design.hpp>
#include <SushiDSP/nodes/cabinet/cabinet_render.hpp>

namespace SushiDSP
{
    /// @brief Sets the delay and the polarity of every response so that it agrees best with the
    /// first one whose file is there, by their cross-correlation. Control thread only.
    /// @param sources One entry per response; a response without one is left alone.
    /// @param sample_rate The rate of the sources.
    /// @return The cabinet with the new delays, the earliest response at none.
    CabinetDesign align_to_first(CabinetDesign design, const CabinetSources& sources,
                                 double sample_rate);
} // namespace SushiDSP
