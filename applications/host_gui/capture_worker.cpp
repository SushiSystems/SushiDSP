/**************************************************************************/
/* capture_worker.cpp                                                     */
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
 * @file capture_worker.cpp
 * @brief Implements the thread that makes responses while the window keeps drawing.
 * @author Mustafa Garip & Sushi Systems
 */

#include "capture_worker.hpp"

#include <chrono>
#include <exception>

CaptureWorker::CaptureWorker(ResponseCapture& capture) noexcept : capture_(capture)
{

}

void CaptureWorker::start(const std::string& tone_path, const std::vector<std::string>& recordings,
                          const SushiDSP::ResponseFormat& format)
{
    job_ = std::async(std::launch::async,
                      [this, tone_path, recordings, format]
                      {
                          return capture_.run(tone_path, recordings, format);
                      });
}

bool CaptureWorker::is_working() const noexcept
{
    return job_.valid();
}

std::optional<CaptureResult> CaptureWorker::take_result()
{
    if (!job_.valid() || job_.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
    {
        return std::nullopt;
    }
    try
    {
        return job_.get();
    }
    catch (const std::exception& error)
    {
        CaptureResult refused;
        refused.refusal = error.what();
        return refused;
    }
}

void CaptureWorker::wait_until_idle() const
{
    if (job_.valid())
    {
        job_.wait();
    }
}
