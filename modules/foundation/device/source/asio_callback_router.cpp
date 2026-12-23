/**************************************************************************/
/* asio_callback_router.cpp                                               */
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
 * @file asio_callback_router.cpp
 * @brief Implements where the callbacks of an ASIO driver lead and how its messages are answered.
 * @author Mustafa Garip
 */

#include <SushiDSP/foundation/device/asio_callback_router.hpp>

#include <cstddef>

#include <SushiDSP/foundation/device/asio_driver_listener.hpp>
#include <SushiDSP/foundation/device/asio_driver_types.hpp>

namespace SushiDSP
{
    namespace
    {
        /// @brief Holds the version of the ASIO interface this library speaks.
        constexpr long K_ENGINE_VERSION = 2L;

        /// @brief Holds the answers a driver understands as yes and no.
        constexpr long K_YES = 1L;
        constexpr long K_NO = 0L;

        /// @brief Returns whether answer_message() answers the message numbered @p selector.
        bool answers(long selector) noexcept
        {
            switch (static_cast<AsioMessageSelector>(selector))
            {
            case AsioMessageSelector::EngineVersion:
            case AsioMessageSelector::ResyncRequest:
            case AsioMessageSelector::LatenciesChanged:
            case AsioMessageSelector::Overload:
                return true;
            default:
                return false;
            }
        }
    } // namespace

    std::atomic<AsioDriverListener*> AsioCallbackRouter::listener_{nullptr};

    RtCounter AsioCallbackRouter::orphan_switches_;

    void AsioCallbackRouter::attach(AsioDriverListener& listener) noexcept
    {
        listener_.store(&listener, std::memory_order_release);
    }

    void AsioCallbackRouter::detach(AsioDriverListener& listener) noexcept
    {
        AsioDriverListener* expected = &listener;
        listener_.compare_exchange_strong(expected, nullptr, std::memory_order_acq_rel);
    }

    void AsioCallbackRouter::buffer_switch(long half, long /*direct_process*/) noexcept
    {
        if (AsioDriverListener* const listener = listener_.load(std::memory_order_acquire))
        {
            listener->on_buffer_switch(static_cast<std::size_t>(half));
            return;
        }
        orphan_switches_.increment();
    }

    void AsioCallbackRouter::sample_rate_did_change(double /*sample_rate*/) noexcept
    {
        notify();
    }

    long AsioCallbackRouter::answer_message(long selector, long value, void* /*message*/,
                                            double* /*option*/) noexcept
    {
        switch (static_cast<AsioMessageSelector>(selector))
        {
        case AsioMessageSelector::SelectorSupported:
            return answers(value) ? K_YES : K_NO;

        case AsioMessageSelector::EngineVersion:
            return K_ENGINE_VERSION;

        case AsioMessageSelector::ResyncRequest:
        case AsioMessageSelector::LatenciesChanged:
        case AsioMessageSelector::Overload:
            notify();
            return K_YES;

        // Answers no: no host here rebuilds its buffers on request (modules/foundation/device/README.md).
        case AsioMessageSelector::ResetRequest:
            notify();
            return K_NO;

        // Declining time stamps keeps the driver on the plain buffer switch.
        case AsioMessageSelector::SupportsTimeInfo:
            return K_NO;
        }
        return K_NO;
    }

    const RtCounter& AsioCallbackRouter::orphan_switches() noexcept
    {
        return orphan_switches_;
    }

    void AsioCallbackRouter::notify() noexcept
    {
        if (AsioDriverListener* const listener = listener_.load(std::memory_order_acquire))
        {
            listener->on_driver_message();
        }
    }
} // namespace SushiDSP
