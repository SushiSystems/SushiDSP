/**************************************************************************/
/* capture_worker.hpp                                                     */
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
 * @file capture_worker.hpp
 * @brief Declares the thread that makes responses while the window keeps drawing.
 * @author Mustafa Garip & Sushi Systems
 * @see response_capture.hpp
 */

#pragma once

#include <future>
#include <optional>
#include <string>
#include <vector>

#include <SushiDSP/foundation/deconvolution/response_finish.hpp>

#include "response_capture.hpp"

/// @brief Runs a ResponseCapture on a thread of its own, one run at a time. GUI thread, apart from
/// the thread it starts.
class CaptureWorker
{
    public:
        /// @param capture Makes the responses; it outlives the worker, and nothing else uses it
        /// while is_working().
        explicit CaptureWorker(ResponseCapture& capture) noexcept;

        /// @brief Starts a run.
        /// @pre is_working() is false.
        void start(const std::string& tone_path, const std::vector<std::string>& recordings,
                   const SushiDSP::ResponseFormat& format);

        /// @brief Reports whether a run was started and its result not taken yet.
        bool is_working() const noexcept;

        /// @brief Takes the result of a run that ended; a run that threw gives its refusal.
        /// @return The result, or nothing while there is none.
        std::optional<CaptureResult> take_result();

        /// @brief Blocks until no response is being computed.
        void wait_until_idle() const;

    private:
        ResponseCapture& capture_;
        std::future<CaptureResult> job_;
};
