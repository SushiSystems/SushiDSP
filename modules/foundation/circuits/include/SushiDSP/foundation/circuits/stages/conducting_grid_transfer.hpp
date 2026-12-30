/**************************************************************************/
/* conducting_grid_transfer.hpp                                           */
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
 * @file conducting_grid_transfer.hpp
 * @brief Declares the transfer of a stage whose grid conducts behind a source and a leak.
 * @author Mustafa Garip
 * @see modules/foundation/circuits/README.md
 */

#pragma once

#include <SushiDSP/foundation/circuits/stages/grid_conduction_law.hpp>
#include <SushiDSP/foundation/circuits/stages/plate_swing.hpp>
#include <SushiDSP/foundation/circuits/stages/stage_transfer.hpp>

namespace SushiDSP
{
    /// @brief An inverting stage whose grid draws current from its source and whose plate is bounded
    /// by its swing.
    class ConductingGridTransfer final : public StageTransfer
    {
        public:
            /// @param source_resistance_ohms Effective source resistance feeding the grid.
            /// @param grid_leak_resistance_ohms The grid-leak resistor to the bias voltage.
            /// @param cathode_bias_volts The grid's DC voltage against the cathode at rest.
            /// @param gain The inverting linear gain from grid to plate.
            /// @pre gain, both resistances, both headrooms and the law's transition are positive.
            ConductingGridTransfer(float source_resistance_ohms, float grid_leak_resistance_ohms,
                                   float cathode_bias_volts, float gain,
                                   const GridConductionLaw& grid_conduction,
                                   const PlateSwing& plate_swing);

            StagePoint at(double excursion_volts) const override;

            double lowest_excursion_volts() const override;

            double highest_excursion_volts() const override;

            double bend_volts() const override;

        private:
            /// @brief The input per volt of excursion with the grid cold, 1 + Rs / Rg.
            double linear_slope_;

            /// @brief The source drop per unit of softplus, Rs times the law's current scale, in volts.
            double conduction_scale_volts_;

            /// @brief The excursion at the knee's centre, the law's threshold above the cathode bias.
            double threshold_excursion_;

            /// @brief The knee's width in volts.
            double transition_;

            /// @brief The inverting linear gain from grid to plate.
            double gain_;

            /// @brief The two headrooms that bound the plate.
            PlateSwing plate_swing_;
    };
} // namespace SushiDSP
