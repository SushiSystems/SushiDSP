/**************************************************************************/
/* benchmark_deconvolver.cpp                                              */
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
 * @file benchmark_deconvolver.cpp
 * @brief Times the making of one ready response from the default test tone.
 * @author Mustafa Garip
 */

#include <cstdint>
#include <cstdio>
#include <vector>

#include <SushiDSP/foundation/benchmark_harness/benchmark_harness.hpp>
#include <SushiDSP/foundation/benchmark_harness/benchmark_registry.hpp>
#include <SushiDSP/foundation/benchmark_harness/nanosecond_clock.hpp>
#include <SushiDSP/foundation/deconvolution/captured_response.hpp>
#include <SushiDSP/foundation/math/sinc_resampler.hpp>

namespace
{
    constexpr int K_REPETITIONS = 15;

    /// @brief Times whole captures; one takes too long for the harness's two thousand periods.
    SushiDSP::bench::Result measure_capture(const char* name, const SushiDSP::TestTone& tone,
                                            const std::vector<float>& recording)
    {
        SushiDSP::bench::SteadyNanosecondClock clock;
        std::vector<double> calls;
        for (int repetition = 0; repetition < K_REPETITIONS; ++repetition)
        {
            const double start = clock.now_nanoseconds();
            const auto results = SushiDSP::capture_responses(tone, {{recording, tone.sample_rate}});
            calls.push_back(clock.now_nanoseconds() - start);
            if (!results.front().response.has_value())
            {
                std::printf("%s: the recording was refused\n", name);
            }
        }
        const auto frames = static_cast<std::uint32_t>(recording.size());
        const SushiDSP::bench::Result result =
            SushiDSP::bench::result_from_calls(name, frames, tone.sample_rate, calls);
        std::printf("%s: median %.0f ms, longest %.0f ms, %d repetitions, %u samples\n", name,
                    result.nanoseconds_per_sample * frames / 1e6,
                    result.maximum_nanoseconds_per_sample * frames / 1e6, K_REPETITIONS, frames);
        return result;
    }

    const SushiDSP::bench::BenchmarkRegistration K_DECONVOLVER_CASE{
        "Deconvolver", []
        {
            const SushiDSP::TestTone tone = SushiDSP::make_test_tone({});
            measure_capture("Deconvolver, one clock", tone, tone.samples);
            measure_capture(
                "Deconvolver, 50 ppm of drift", tone,
                SushiDSP::SincResampler::resample(tone.samples, 48000.0, 48000.0 * (1.0 + 50e-6)));
        }};
} // namespace
