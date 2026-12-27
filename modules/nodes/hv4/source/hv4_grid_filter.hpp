/**************************************************************************/
/* hv4_grid_filter.hpp                                                    */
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
 * @file hv4_grid_filter.hpp
 * @brief Declares the cathode shelf and the input-capacitance pole ahead of one HV-4 stage.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <SushiDSP/foundation/math/biquad.hpp>

namespace SushiDSP::Hv4Parts
{
    /// @brief The figures of one stage's two linear corners.
    struct GridFilterFigures
    {
            double shelf_zero_hz; ///< The cathode capacitor against its resistor.
            double shelf_pole_hz; ///< The same capacitor against the cathode's impedance.
    };

    /// @brief Filters a grid's signal by its stage's cathode shelf and its Miller pole.
    class GridFilter
    {
        public:
            /// @param sample_rate The rate process_sample() is called at, in hertz.
            /// @param source_ohms What drives the grid's capacitance; 0 when the network ahead of
            /// this filter already holds that capacitance.
            /// @param grid_farads The capacitance at the grid.
            GridFilter(double sample_rate, const GridFilterFigures& figures, double source_ohms,
                       double grid_farads);

            /// @brief Processes one sample at the grid.
            float process_sample(float input)
            {
                return miller_.process_sample(cathode_shelf_.process_sample(input));
            }

            /// @brief Clears both filters.
            void reset()
            {
                cathode_shelf_.reset();
                miller_.reset();
            }

        private:
            /// @brief The gain the cathode capacitor gives back above its corner.
            Biquad cathode_shelf_;

            /// @brief The grid's capacitance against what drives it.
            Biquad miller_;
    };
} // namespace SushiDSP::Hv4Parts
