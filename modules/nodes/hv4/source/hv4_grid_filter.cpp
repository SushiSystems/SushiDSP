/**************************************************************************/
/* hv4_grid_filter.cpp                                                    */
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
 * @file hv4_grid_filter.cpp
 * @brief Implements the two linear corners ahead of one HV-4 stage.
 * @author Mustafa Garip & Sushi Systems
 */

#include "hv4_grid_filter.hpp"

namespace SushiDSP::Hv4Parts
{
    GridFilter::GridFilter(double sample_rate, const GridFilterFigures& figures, double source_ohms,
                           double grid_farads)
    {
        constexpr double K_PI = 3.14159265358979323846;
        cathode_shelf_.set_first_order_shelf(sample_rate, figures.shelf_zero_hz,
                                             figures.shelf_pole_hz,
                                             figures.shelf_zero_hz / figures.shelf_pole_hz);
        if (source_ohms > 0.0)
        {
            miller_.set_one_pole_low_pass(sample_rate,
                                          1.0 / (2.0 * K_PI * source_ohms * grid_farads));
        }
    }
} // namespace SushiDSP::Hv4Parts
