/**************************************************************************/
/* complex_system.hpp                                                     */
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
 * @file complex_system.hpp
 * @brief Defines the solver of a small complex system of equations.
 * @author Mustafa Garip
 */

#pragma once

#include <complex>
#include <cstddef>
#include <utility>
#include <vector>

namespace SushiDSP::Detail
{
    /// @brief Solves a square system for several right sides by elimination with row exchange.
    /// @param matrix The system, row by row; used up.
    /// @param right The right sides, row by row; replaced by the solutions.
    inline void solve_system(std::vector<std::complex<double>>& matrix,
                             std::vector<std::complex<double>>& right, std::size_t size,
                             std::size_t sides)
    {
        for (std::size_t column = 0; column < size; ++column)
        {
            std::size_t pivot = column;
            for (std::size_t row = column + 1; row < size; ++row)
            {
                if (std::norm(matrix[row * size + column]) >
                    std::norm(matrix[pivot * size + column]))
                {
                    pivot = row;
                }
            }
            if (pivot != column)
            {
                for (std::size_t k = 0; k < size; ++k)
                {
                    std::swap(matrix[pivot * size + k], matrix[column * size + k]);
                }
                for (std::size_t k = 0; k < sides; ++k)
                {
                    std::swap(right[pivot * sides + k], right[column * sides + k]);
                }
            }
            const std::complex<double> inverse = 1.0 / matrix[column * size + column];
            for (std::size_t row = column + 1; row < size; ++row)
            {
                const std::complex<double> factor = matrix[row * size + column] * inverse;
                for (std::size_t k = column + 1; k < size; ++k)
                {
                    matrix[row * size + k] -= factor * matrix[column * size + k];
                }
                for (std::size_t k = 0; k < sides; ++k)
                {
                    right[row * sides + k] -= factor * right[column * sides + k];
                }
            }
        }
        for (std::size_t row = size; row-- > 0;)
        {
            const std::complex<double> inverse = 1.0 / matrix[row * size + row];
            for (std::size_t k = 0; k < sides; ++k)
            {
                std::complex<double> sum = right[row * sides + k];
                for (std::size_t column = row + 1; column < size; ++column)
                {
                    sum -= matrix[row * size + column] * right[column * sides + k];
                }
                right[row * sides + k] = sum * inverse;
            }
        }
    }
} // namespace SushiDSP::Detail
