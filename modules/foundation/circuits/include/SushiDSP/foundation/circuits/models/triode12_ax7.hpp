/**************************************************************************/
/* triode12_ax7.hpp                                                       */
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
 * @file triode12_ax7.hpp
 * @brief Defines the stateless Koren 12AX7 triode model with Norman's grid law.
 * @author Mustafa Garip
 */

#pragma once

#include <SushiDSP/foundation/circuits/models/koren_triode.hpp>

namespace SushiDSP
{
    /// @brief The 12AX7's figures, transcribed from docs/reference/spice/models/12ax7_koren.sub.
    inline constexpr KorenFigures K_TRIODE12_AX7_FIGURES{100.0, 1.4, 1060.0, 600.0, 300.0};

    /// @brief The Koren 12AX7, the triode a DK circuit takes as a port.
    class Triode12AX7 : public KorenTriode
    {
        public:
            constexpr Triode12AX7() : KorenTriode(K_TRIODE12_AX7_FIGURES)
            {
            }
    };
} // namespace SushiDSP
