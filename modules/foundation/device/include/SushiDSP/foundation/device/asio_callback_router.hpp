/**************************************************************************/
/* asio_callback_router.hpp                                               */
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
 * @file asio_callback_router.hpp
 * @brief Declares the plain functions an ASIO driver calls back, and where they lead.
 * @author Mustafa Garip
 * @see modules/foundation/device/README.md
 */

#pragma once

#include <atomic>

#include <SushiDSP/foundation/core/rt_counter.hpp>

namespace SushiDSP
{
    class AsioDriverListener;

    /// @brief Hands the callbacks of the one open ASIO driver to its listener.
    ///
    /// An ASIO callback carries no context, so the listener is process-wide and every adapter shares
    /// this one. The signatures are those of the ASIO interface, whose integers are `long`.
    /// @pre At most one driver is open at a time, whichever backend opened it.
    class AsioCallbackRouter final
    {
        public:
            AsioCallbackRouter() = delete;

            /// @brief Sends every callback to @p listener from now on.
            static void attach(AsioDriverListener& listener) noexcept;

            /// @brief Stops sending callbacks to @p listener; another one attached since stays.
            static void detach(AsioDriverListener& listener) noexcept;

            /// @brief Passes a block on, or counts it when no listener is attached.
            static void buffer_switch(long half, long direct_process) noexcept;

            /// @brief Passes a clock change on as a message.
            static void sample_rate_did_change(double sample_rate) noexcept;

            /// @brief Answers a driver's message, and passes on those that tell of a disturbance.
            static long answer_message(long selector, long value, void* message, double* option) noexcept;

            /// @brief Returns the blocks that arrived while no listener was attached.
            [[nodiscard]] static const RtCounter& orphan_switches() noexcept;

        private:
            /// @brief Passes a message on, if a listener is attached.
            static void notify() noexcept;

            /// @brief The listener attached last, or null.
            static std::atomic<AsioDriverListener*> listener_;

            /// @brief The blocks that arrived while listener_ was null.
            static RtCounter orphan_switches_;
    };
} // namespace SushiDSP
