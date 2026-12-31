/**************************************************************************/
/* benchmark_cabinet_compiler.cpp                                         */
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
 * @file benchmark_cabinet_compiler.cpp
 * @brief Times how long a person waits for a box and for a microphone that moves.
 * @author Mustafa Garip
 */

#include <algorithm>
#include <chrono>
#include <cstdio>

#include <SushiDSP/foundation/benchmark_harness/benchmark_harness.hpp>
#include <SushiDSP/foundation/benchmark_harness/benchmark_registry.hpp>
#include <SushiDSP/nodes/cabinet/cabinet_compiler.hpp>

namespace
{
    using Clock = std::chrono::steady_clock;

    /// @brief Returns how many milliseconds have passed since a moment.
    double milliseconds_since(Clock::time_point start)
    {
        return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
    }

    /// @brief Prints the shortest of five first compiles of a layout and of five moves of its
    /// microphone.
    void print_compile_times(SushiDSP::CabinetLayout layout, float back_opening)
    {
        SushiDSP::CabinetBuild build = SushiDSP::build_of(layout);
        build.back_opening = back_opening;
        double box = 1.0e9;
        double move = 1.0e9;
        for (int run = 0; run < 5; ++run)
        {
            SushiDSP::CabinetCompiler compiler(SushiDSP::bench::K_SAMPLE_RATE);
            SushiDSP::ComputedMicrophone microphone;
            Clock::time_point start = Clock::now();
            compiler.compile(build, microphone, {});
            box = std::min(box, milliseconds_since(start));
            microphone.distance_mm += 10.0f;
            start = Clock::now();
            compiler.compile(build, microphone, {});
            move = std::min(move, milliseconds_since(start));
        }
        std::printf("%s, %.0f %% open: a new box %.1f ms, a moved microphone %.1f ms\n",
                    SushiDSP::layout_figures(layout).name,
                    100.0 * static_cast<double>(back_opening), box, move);
    }

    const SushiDSP::bench::BenchmarkRegistration K_CABINET_COMPILER_CASE{
        "CabinetCompiler", []
        {
            print_compile_times(SushiDSP::CabinetLayout::OneByTwelve, 0.0f);
            print_compile_times(SushiDSP::CabinetLayout::OneByTwelve, 1.0f);
            print_compile_times(SushiDSP::CabinetLayout::FourByTwelve, 0.0f);
            print_compile_times(SushiDSP::CabinetLayout::FourByTwelve, 1.0f);
        }};
} // namespace
