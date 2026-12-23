/**************************************************************************/
/* test_asio_callback_router.cpp                                          */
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
 * @file test_asio_callback_router.cpp
 * @brief Tests where the callbacks of an ASIO driver lead and how its messages are answered.
 * @author Mustafa Garip
 */

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include <SushiDSP/foundation/device/asio_callback_router.hpp>
#include <SushiDSP/foundation/device/asio_driver_listener.hpp>
#include <SushiDSP/foundation/device/asio_driver_types.hpp>

namespace
{
    using SushiDSP::AsioCallbackRouter;
    using SushiDSP::AsioMessageSelector;

    /// @brief Writes down what reaches it, and is attached for as long as it lives.
    class AttachedListener final : public SushiDSP::AsioDriverListener
    {
        public:
            AttachedListener()
            {
                AsioCallbackRouter::attach(*this);
            }

            ~AttachedListener()
            {
                AsioCallbackRouter::detach(*this);
            }

            AttachedListener(const AttachedListener&) = delete;
            AttachedListener& operator=(const AttachedListener&) = delete;
            AttachedListener(AttachedListener&&) = delete;
            AttachedListener& operator=(AttachedListener&&) = delete;

            void on_buffer_switch(std::size_t half) noexcept override
            {
                halves.push_back(half);
            }

            void on_driver_message() noexcept override
            {
                ++messages;
            }

            std::vector<std::size_t> halves; /**< The halves switched to, in order. */
            int messages = 0;                /**< The messages passed on. */
    };

    /// @brief Sends the message @p selector with @p value the way a driver does.
    long send(AsioMessageSelector selector, long value = 0)
    {
        return AsioCallbackRouter::answer_message(static_cast<long>(selector), value, nullptr, nullptr);
    }

    /// @brief Holds one message, its answer and whether the listener hears of it.
    struct MessageCase
    {
            const char* name;             /**< The case's name. */
            AsioMessageSelector selector; /**< The message. */
            long answer;                  /**< What the driver must be told. */
            int passed_on;                /**< How many messages the listener must count. */
            long is_supported;            /**< The answer to whether the host knows the message. */
    };

    class Small_AsioCallbackRouterMessage : public ::testing::TestWithParam<MessageCase>
    {

    };
} // namespace

TEST_P(Small_AsioCallbackRouterMessage, TheDriverGetsItsAnswerAndTheListenerHearsOfDisturbances)
{
    const AttachedListener listener;

    EXPECT_EQ(send(GetParam().selector), GetParam().answer);
    EXPECT_EQ(listener.messages, GetParam().passed_on);
}

TEST_P(Small_AsioCallbackRouterMessage, TheHostSaysWhichMessagesItKnows)
{
    const long answer =
        send(AsioMessageSelector::SelectorSupported, static_cast<long>(GetParam().selector));

    EXPECT_EQ(answer, GetParam().is_supported);
}

INSTANTIATE_TEST_SUITE_P(
    Messages, Small_AsioCallbackRouterMessage,
    ::testing::Values(MessageCase{"engine_version", AsioMessageSelector::EngineVersion, 2, 0, 1},
                      MessageCase{"reset_request", AsioMessageSelector::ResetRequest, 0, 1, 0},
                      MessageCase{"resync_request", AsioMessageSelector::ResyncRequest, 1, 1, 1},
                      MessageCase{"latencies_changed", AsioMessageSelector::LatenciesChanged, 1, 1, 1},
                      MessageCase{"time_info", AsioMessageSelector::SupportsTimeInfo, 0, 0, 0},
                      MessageCase{"overload", AsioMessageSelector::Overload, 1, 1, 1},
                      MessageCase{"unknown", static_cast<AsioMessageSelector>(99), 0, 0, 0}),
    [](const ::testing::TestParamInfo<MessageCase>& info)
    {
        return std::string(info.param.name);
    });

TEST(Small_AsioCallbackRouter, ABlockReachesTheAttachedListener)
{
    const AttachedListener listener;

    AsioCallbackRouter::buffer_switch(1, 0);

    EXPECT_EQ(listener.halves, std::vector<std::size_t>{1});
}

TEST(Small_AsioCallbackRouter, AClockChangeCountsAsAMessage)
{
    const AttachedListener listener;

    AsioCallbackRouter::sample_rate_did_change(44100.0);

    EXPECT_EQ(listener.messages, 1);
}

TEST(Small_AsioCallbackRouter, ABlockWithoutAListenerIsCounted)
{
    const std::uint64_t before = AsioCallbackRouter::orphan_switches().value();

    AsioCallbackRouter::buffer_switch(0, 0);

    EXPECT_EQ(AsioCallbackRouter::orphan_switches().value(), before + 1);
}

TEST(Small_AsioCallbackRouter, DetachingAnEarlierListenerKeepsTheLaterOne)
{
    AttachedListener earlier;
    const AttachedListener later;

    AsioCallbackRouter::detach(earlier);
    AsioCallbackRouter::buffer_switch(0, 0);

    EXPECT_EQ(later.halves, std::vector<std::size_t>{0});
}
