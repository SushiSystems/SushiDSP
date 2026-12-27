/**************************************************************************/
/* cabinet_sound.hpp                                                      */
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
 * @file cabinet_sound.hpp
 * @brief Declares the port that turns a cabinet's recipe into its sound.
 * @author Mustafa Garip
 */

#pragma once

#include <SushiDSP/foundation/io/ir.hpp>
#include <SushiDSP/nodes/cabinet/cabinet_design.hpp>

/// @brief Computes what a cabinet's recipe sounds like. GUI thread only.
class CabinetSound
{
    public:
        virtual ~CabinetSound() = default;

        /// @brief Computes what a recipe sounds like, as one response.
        virtual SushiDSP::Ir render_design(const SushiDSP::CabinetDesign& design) = 0;
};
