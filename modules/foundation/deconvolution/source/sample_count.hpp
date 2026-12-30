/**************************************************************************/
/* sample_count.hpp                                                       */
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
 * @file sample_count.hpp
 * @brief Defines the conversions to numbers of samples the module's files share.
 * @author Mustafa Garip
 */

#pragma once

#include <cmath>
#include <cstddef>

namespace SushiDSP
{
    /// @brief Returns the whole number of samples nearest to a time.
    inline std::size_t samples_in(double seconds, double sample_rate)
    {
        return static_cast<std::size_t>(std::lround(seconds * sample_rate));
    }

    /// @brief Returns the smallest power of two that is not below a value.
    inline std::size_t power_of_two_over(std::size_t value) noexcept
    {
        std::size_t size = 1;
        while (size < value)
        {
            size <<= 1;
        }
        return size;
    }
} // namespace SushiDSP
