/**************************************************************************/
/* conducting_grid_transfer.cpp                                           */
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
 * @file conducting_grid_transfer.cpp
 * @brief Implements the transfer of a stage with a conducting grid.
 * @author Mustafa Garip
 */

#include <SushiDSP/foundation/circuits/stages/conducting_grid_transfer.hpp>

#include <algorithm>

#include <SushiDSP/foundation/circuits/models/soft_transition.hpp>

namespace SushiDSP
{
    ConductingGridTransfer::ConductingGridTransfer(float source_resistance_ohms,
                                                   float grid_leak_resistance_ohms,
                                                   float cathode_bias_volts, float gain,
                                                   const GridConductionLaw& grid_conduction,
                                                   const PlateSwing& plate_swing)
        : linear_slope_(1.0 +
                        static_cast<double>(source_resistance_ohms) / grid_leak_resistance_ohms),
          conduction_scale_volts_(static_cast<double>(source_resistance_ohms) *
                                  grid_conduction.scale_amps),
          threshold_excursion_(static_cast<double>(grid_conduction.threshold_volts) -
                               cathode_bias_volts),
          transition_(grid_conduction.transition_volts), gain_(gain), plate_swing_(plate_swing)
    {
    }

    StagePoint ConductingGridTransfer::at(double excursion_volts) const
    {
        double softplus = 0.0;
        double logistic = 0.0;
        models::softplus_and_logistic((excursion_volts - threshold_excursion_) / transition_,
                                      softplus, logistic);
        const double plate = -gain_ * excursion_volts;
        const double input_slope =
            linear_slope_ + conduction_scale_volts_ / transition_ * logistic;
        return {linear_slope_ * excursion_volts + conduction_scale_volts_ * softplus, input_slope,
                plate_swing_.bound(plate), -gain_ * plate_swing_.bound_slope(plate) / input_slope};
    }

    double ConductingGridTransfer::lowest_excursion_volts() const
    {
        return -PlateSwing::K_REACH * plate_swing_.headroom_to_supply_volts / gain_;
    }

    double ConductingGridTransfer::highest_excursion_volts() const
    {
        return PlateSwing::K_REACH * plate_swing_.headroom_to_bottom_volts / gain_;
    }

    double ConductingGridTransfer::bend_volts() const
    {
        return std::min({transition_, plate_swing_.headroom_to_supply_volts / gain_,
                         plate_swing_.headroom_to_bottom_volts / gain_});
    }
} // namespace SushiDSP
