/**************************************************************************/
/* engine_clock.cpp                                                       */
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
 * @file engine_clock.cpp
 * @brief Implements the clock a program's time is measured with.
 * @author Mustafa Garip
 */

#include "engine_clock.hpp"

namespace SushiDSP
{
    EngineClock::EngineClock(const wasm_engine_t& engine)
        : thread_(
              [this, &engine]
              {
                  run(engine);
              })
    {
    }

    EngineClock::~EngineClock()
    {
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            stopped_ = true;
        }
        woken_.notify_one();
        thread_.join();
    }

    void EngineClock::run(const wasm_engine_t& engine)
    {
        std::unique_lock<std::mutex> lock(mutex_);
        while (!woken_.wait_for(lock, K_EPOCH,
                                [this]
                                {
                                    return stopped_;
                                }))
        {
            wasmtime_engine_increment_epoch(&engine);
        }
    }
} // namespace SushiDSP
