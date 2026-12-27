/**************************************************************************/
/* cabinet_source.cpp                                                     */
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
 * @file cabinet_source.cpp
 * @brief Implements the reading of a response's sound.
 * @author Mustafa Garip
 */

#include <SushiDSP/nodes/cabinet/cabinet_source.hpp>

#include <utility>

#include <SushiDSP/foundation/io/ir_loader.hpp>
#include <SushiDSP/foundation/io/response_conditioning.hpp>
#include <SushiDSP/foundation/io/sha256.hpp>
#include <SushiDSP/nodes/cabinet/cabinet_design.hpp>

namespace SushiDSP
{
    std::string response_hash(const std::vector<float>& samples)
    {
        return sha256_hex(samples.data(), samples.size() * sizeof(float));
    }

    CabinetSource make_cabinet_source(std::vector<float> samples, double source_rate,
                                      double sample_rate)
    {
        CabinetSource source;
        source.hash = response_hash(samples);

        IrLoadOptions whole;
        whole.max_length_ms = CabinetResponse::K_LATEST_START_MS + CabinetResponse::K_LONGEST_MS;
        whole.fade_ms = 0.0f;
        whole.normalise = false;
        Ir response = IrLoader::prepare(std::move(samples), source_rate, sample_rate, whole);

        const IrLoadOptions rest;
        IrLoadOptions heard = rest;
        heard.normalise = false;
        source.gain = band_level_gain(
            IrLoader::prepare(response.samples, sample_rate, sample_rate, heard).samples,
            sample_rate, rest.normalise_low_hz, rest.normalise_high_hz);
        source.samples = std::move(response.samples);
        source.sample_rate = sample_rate;
        return source;
    }
} // namespace SushiDSP
