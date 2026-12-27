/**************************************************************************/
/* cathode_follower.hpp                                                   */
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
 * @file cathode_follower.hpp
 * @brief Defines the small-signal figures of a 12AX7 cathode follower.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

namespace SushiDSP
{
    /// @brief What a cathode follower does to the plate it is coupled to.
    struct CathodeFollower
    {
            double gain;        ///< The gain from its grid to its cathode.
            double output_ohms; ///< The resistance it drives its load through.
    };

    /// @brief A 12AX7 over 100 kOhm: mu 100 and ra 62.5 kOhm give 0.984 and 615 ohms.
    inline constexpr CathodeFollower K_TRIODE12_AX7_FOLLOWER{0.984, 615.0};
} // namespace SushiDSP
