/**************************************************************************/
/* test_capture_worker.cpp                                                */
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
 * @file test_capture_worker.cpp
 * @brief Checks that a run on the worker's thread hands its result back once.
 * @author Mustafa Garip & Sushi Systems
 */

#include <optional>

#include <gtest/gtest.h>

#include "audio_files.hpp"
#include "capture_worker.hpp"
#include "response_capture.hpp"

namespace
{
    /// @brief Holds a worker over files in memory, none of which exists.
    class Medium_CaptureWorker : public ::testing::Test
    {
        protected:
            SushiDSP::host::InMemoryAudioFiles files_;
            ResponseCapture capture_{files_};
            CaptureWorker worker_{capture_};
    };
} // namespace

TEST_F(Medium_CaptureWorker, AWorkerThatWasNotStartedHasNoResult)
{
    EXPECT_FALSE(worker_.is_working());
    EXPECT_FALSE(worker_.take_result().has_value());
}

TEST_F(Medium_CaptureWorker, AResultIsHandedOverOnce)
{
    worker_.start("memory/no_tone.wav", {"memory/no_recording.wav"}, {});
    EXPECT_TRUE(worker_.is_working());
    worker_.wait_until_idle();

    const std::optional<CaptureResult> result = worker_.take_result();

    ASSERT_TRUE(result.has_value());
    EXPECT_NE(result->refusal, "");
    EXPECT_FALSE(worker_.is_working());
    EXPECT_FALSE(worker_.take_result().has_value());
}
