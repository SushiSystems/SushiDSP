/**************************************************************************/
/* amplifier_goldens.hpp                                                  */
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
 * @file amplifier_goldens.hpp
 * @brief Compares an amplifier's channels with their golden files.
 * @author Mustafa Garip & Sushi Systems
 * @see tests/README.md
 */

#pragma once

#include <ostream>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/core/node_descriptor.hpp>
#include <SushiDSP/foundation/golden_compare/golden_file.hpp>
#include <SushiDSP/foundation/signal_measure/render.hpp>

#include "support/amplifier_bench.hpp"

namespace TestSupport
{
    /// @brief Holds a golden file, the rate it was rendered at and the panel it holds.
    struct GoldenPanel
    {
            const char* file;           ///< Holds the file's name without its extension.
            double sample_rate;         ///< Holds the rate, in hertz.
            std::vector<Setting> panel; ///< Holds the controls that leave their defaults.
    };

    /// @brief Prints a golden panel as its file's name.
    inline void PrintTo(const GoldenPanel& golden, std::ostream* out)
    {
        *out << golden.file;
    }

    /// @brief Names a test case after its golden file.
    inline std::string golden_name(const ::testing::TestParamInfo<GoldenPanel>& info)
    {
        return info.param.file;
    }

    /// @brief Returns the residual between a panel's render and its golden file, in decibels; a
    /// missing file reads 0 dB.
    /// @param directory Holds the folder of the files.
    inline double golden_residual_db(const SushiDSP::NodeDescriptor& descriptor,
                                     const char* directory, const GoldenPanel& golden)
    {
        const AmplifierBench bench(descriptor);
        const std::vector<float> rendered = SushiDSP::measure::render(
            *bench.node_with(golden.panel), SushiDSP::golden::stimulus(golden.sample_rate),
            golden.sample_rate, AmplifierBench::K_BLOCK);
        return SushiDSP::golden::compare_or_regenerate(directory, golden.file, rendered);
    }

    /// @brief Holds how far a render may leave its file: the last-bit differences between builds
    /// that a saturating chain amplifies.
    inline constexpr double K_GOLDEN_RESIDUAL_BOUND_DB = -80.0;
} // namespace TestSupport
