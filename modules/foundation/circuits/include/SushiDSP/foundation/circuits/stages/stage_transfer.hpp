/**************************************************************************/
/* stage_transfer.hpp                                                     */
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
 * @file stage_transfer.hpp
 * @brief Declares what a tube stage without memory gives for each state of its grid.
 * @author Mustafa Garip
 * @see modules/foundation/circuits/README.md
 */

#pragma once

namespace SushiDSP
{
    /// @brief One state of a stage: what drives the grid there, and what the plate gives.
    struct StagePoint
    {
            double input_volts;  ///< The input that puts the grid there.
            double input_slope;  ///< The input's derivative over the excursion, always positive.
            double output_volts; ///< The plate's output.
            double output_slope; ///< The output's derivative over the input.
    };

    /// @brief A tube stage whose output depends on its input alone, given over the grid's excursion
    /// from rest: there both are closed forms, while the output over the input is not.
    class StageTransfer
    {
        public:
            virtual ~StageTransfer() = default;

            /// @brief Evaluates the stage with its grid at one excursion from rest.
            [[nodiscard]] virtual StagePoint at(double excursion_volts) const = 0;

            /// @brief Returns the excursion under which the output no longer moves.
            [[nodiscard]] virtual double lowest_excursion_volts() const = 0;

            /// @brief Returns the excursion over which the output no longer moves.
            [[nodiscard]] virtual double highest_excursion_volts() const = 0;

            /// @brief Returns the width of the transfer's sharpest bend, in volts of excursion.
            [[nodiscard]] virtual double bend_volts() const = 0;
    };
} // namespace SushiDSP
