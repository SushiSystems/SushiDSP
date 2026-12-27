/**************************************************************************/
/* engine_clock.hpp                                                       */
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
 * @file engine_clock.hpp
 * @brief Declares the clock a program's time is measured with.
 * @author Mustafa Garip
 */

#pragma once

#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>

#include <wasmtime.h>

namespace SushiDSP
{
    /// @brief Holds how long one epoch of an engine lasts.
    inline constexpr std::chrono::milliseconds K_EPOCH{50};

    /// @brief Moves an engine's epoch on for as long as it lives. A program checks the epoch in
    /// every loop, so one that never returns is cut off.
    class EngineClock final
    {
        public:
            /// @brief Starts the clock's thread.
            /// @param engine Outlives this clock.
            explicit EngineClock(const wasm_engine_t& engine);

            /// @brief Stops the thread and waits for it.
            ~EngineClock();

            EngineClock(const EngineClock&) = delete;
            EngineClock& operator=(const EngineClock&) = delete;
            EngineClock(EngineClock&&) = delete;
            EngineClock& operator=(EngineClock&&) = delete;

        private:
            /// @brief Counts epochs until the clock is stopped.
            void run(const wasm_engine_t& engine);

            std::mutex mutex_;
            std::condition_variable woken_;
            bool stopped_ = false;
            std::thread thread_;
    };
} // namespace SushiDSP
