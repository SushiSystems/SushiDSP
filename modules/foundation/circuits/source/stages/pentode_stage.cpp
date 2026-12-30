/**************************************************************************/
/* pentode_stage.cpp                                                      */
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
 * @file pentode_stage.cpp
 * @brief Implements the push-pull half over its tabulated transfer.
 * @author Mustafa Garip
 */

#include <SushiDSP/foundation/circuits/stages/pentode_stage.hpp>

#include <SushiDSP/foundation/circuits/stages/conducting_grid_transfer.hpp>

namespace SushiDSP
{
    PentodeStage::PentodeStage(float source_resistance_ohms, float grid_leak_resistance_ohms,
                               float cathode_bias_volts, float gain,
                               const GridConductionLaw& grid_conduction,
                               const PlateSwing& plate_swing)
        : transfer_(ConductingGridTransfer(source_resistance_ohms, grid_leak_resistance_ohms,
                                           cathode_bias_volts, gain, grid_conduction, plate_swing))
    {
    }

    PentodeStage::PentodeStage(const PowerTubePreset& preset)
        : PentodeStage(preset.source_resistance_ohms, preset.grid_leak_resistance_ohms,
                       preset.cathode_bias_volts, preset.gain, preset.grid_conduction,
                       preset.plate_swing)
    {
    }

    float PentodeStage::process_sample(float input_voltage)
    {
        return transfer_.process(input_voltage);
    }

    void PentodeStage::reset()
    {
        transfer_.reset();
    }
} // namespace SushiDSP
