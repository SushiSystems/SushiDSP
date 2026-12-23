/**************************************************************************/
/* test_clap_extensions.cpp                                               */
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
 * @file test_clap_extensions.cpp
 * @brief Checks what a workstation reads and writes through the plugin's extensions.
 * @author Mustafa Garip & Sushi Systems
 */

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

#include <gtest/gtest.h>

#include <clap/clap.h>

#include "clap_extensions.hpp"
#include "clap_plugin.hpp"
#include "rig_controller.hpp"
#include "applications/host_gui/rig_steps.hpp"

namespace
{
    using SushiDSP::Plugin::ClapRigPlugin;
    using SushiDSP::Plugin::find_extension;

    constexpr double K_RATE = 48000.0;
    constexpr std::uint32_t K_BLOCK = 256;

    /// @brief Returns a preset of one limiter at 8:1.
    std::string limiter_preset()
    {
        RigController rig({K_RATE, K_BLOCK, 2});
        rig.set_parameter(TestSupport::append_slot(rig, "sushidsp.fet_limiter"), "ratio", 1.0f);
        rig.publish();
        return rig.save_rig_to_json();
    }

    /// @brief Holds a text a plugin reads its state from.
    struct Source
    {
            std::string text;    ///< Holds the whole text.
            std::size_t at = 0;  ///< Holds the next byte to read.
    };

    /// @brief Hands out a source's next bytes.
    std::int64_t CLAP_ABI read_source(const clap_istream_t* stream, void* buffer,
                                      std::uint64_t size)
    {
        auto& source = *static_cast<Source*>(stream->ctx);
        const std::size_t count =
            std::min(static_cast<std::size_t>(size), source.text.size() - source.at);
        std::memcpy(buffer, source.text.data() + source.at, count);
        source.at += count;
        return static_cast<std::int64_t>(count);
    }

    /// @brief Takes at most a hundred bytes at a time, as a stream may.
    std::int64_t CLAP_ABI write_a_part(const clap_ostream_t* stream, const void* buffer,
                                       std::uint64_t size)
    {
        const std::size_t count = std::min<std::size_t>(static_cast<std::size_t>(size), 100);
        static_cast<std::string*>(stream->ctx)->append(static_cast<const char*>(buffer), count);
        return static_cast<std::int64_t>(count);
    }

    /// @brief Ignores a request of the plugin.
    void CLAP_ABI ignore_request(const clap_host_t*)
    {

    }

    /// @brief Offers a plugin nothing.
    const void* CLAP_ABI no_extension(const clap_host_t*, const char*)
    {
        return nullptr;
    }

    /// @brief Builds a host that offers nothing.
    clap_host_t make_host()
    {
        clap_host_t host{};
        host.clap_version = CLAP_VERSION_INIT;
        host.name = "test";
        host.get_extension = &no_extension;
        host.request_restart = &ignore_request;
        host.request_process = &ignore_request;
        host.request_callback = &ignore_request;
        return host;
    }

    /// @brief Holds an active plugin with a limiter at 8:1.
    class Medium_ClapExtensions : public ::testing::Test
    {
        protected:
            Medium_ClapExtensions() : host_(make_host()), plugin_(ClapRigPlugin::create(&host_))
            {
                plugin_->init(plugin_);
                plugin_->activate(plugin_, K_RATE, 1, K_BLOCK);
                EXPECT_TRUE(load(limiter_preset()));
            }

            ~Medium_ClapExtensions() override
            {
                plugin_->deactivate(plugin_);
                plugin_->destroy(plugin_);
            }

            /// @brief Loads a text as the plugin's state.
            bool load(const std::string& text)
            {
                Source source{text};
                const clap_istream_t stream{&source, &read_source};
                return state().load(plugin_, &stream);
            }

            /// @brief Returns the extension that keeps the state.
            static const clap_plugin_state_t& state()
            {
                return *static_cast<const clap_plugin_state_t*>(find_extension(CLAP_EXT_STATE));
            }

            /// @brief Returns the extension that lists the parameters.
            static const clap_plugin_params_t& params()
            {
                return *static_cast<const clap_plugin_params_t*>(find_extension(CLAP_EXT_PARAMS));
            }

            /// @brief Returns the listed parameter of a name; id 0xFFFFFFFF when there is none.
            clap_param_info_t parameter(const char* name) const
            {
                clap_param_info_t info{};
                for (std::uint32_t index = 0; params().get_info(plugin_, index, &info); ++index)
                {
                    if (std::strcmp(info.name, name) == 0)
                    {
                        return info;
                    }
                }
                info.id = 0xFFFFFFFFu;
                return info;
            }

            clap_host_t host_;
            const clap_plugin_t* plugin_;
    };
} // namespace

TEST(Small_ClapExtensions, AnExtensionThePluginLacksIsNotFound)
{
    EXPECT_EQ(find_extension("clap.no-such-extension"), nullptr);
    EXPECT_EQ(find_extension(nullptr), nullptr);
}

TEST(Small_ClapExtensions, OneStereoPortGoesInAndOneComesOut)
{
    const auto& ports =
        *static_cast<const clap_plugin_audio_ports_t*>(find_extension(CLAP_EXT_AUDIO_PORTS));
    clap_audio_port_info_t info{};

    EXPECT_EQ(ports.count(nullptr, true), 1u);
    EXPECT_EQ(ports.count(nullptr, false), 1u);
    ASSERT_TRUE(ports.get(nullptr, 0, true, &info));
    EXPECT_EQ(info.channel_count, 2u);
    EXPECT_FALSE(ports.get(nullptr, 1, true, &info));
}

TEST_F(Medium_ClapExtensions, AParameterIsListedWithItsRangeAndItsProduct)
{
    const clap_param_info_t attack = parameter("Attack");

    EXPECT_EQ(attack.min_value, 20.0);
    EXPECT_EQ(attack.max_value, 800.0);
    EXPECT_STREQ(attack.module, "1 FET Limiter");
}

TEST_F(Medium_ClapExtensions, ASwitchMovesInStepsAndAKnobDoesNot)
{
    EXPECT_NE(parameter("Ratio").flags & CLAP_PARAM_IS_STEPPED, 0u);
    EXPECT_EQ(parameter("Attack").flags & CLAP_PARAM_IS_STEPPED, 0u);
}

TEST_F(Medium_ClapExtensions, AParametersValueIsTheLoadedRigs)
{
    double value = 0.0;

    ASSERT_TRUE(params().get_value(plugin_, parameter("Ratio").id, &value));

    EXPECT_EQ(value, 1.0);
}

TEST_F(Medium_ClapExtensions, AValueIsWrittenWithItsUnitAndAStepByItsName)
{
    char knob[32] = {};
    char step[32] = {};

    ASSERT_TRUE(params().value_to_text(plugin_, parameter("Attack").id, 200.0, knob, 32));
    ASSERT_TRUE(params().value_to_text(plugin_, parameter("Ratio").id, 1.0, step, 32));

    EXPECT_STREQ(knob, "200.000 us");
    EXPECT_STREQ(step, "8:1");
}

TEST_F(Medium_ClapExtensions, ATextIsReadBackAsTheValueItWasWrittenFor)
{
    double knob = 0.0;
    double step = 0.0;

    ASSERT_TRUE(params().text_to_value(plugin_, parameter("Attack").id, "200.000 us", &knob));
    ASSERT_TRUE(params().text_to_value(plugin_, parameter("Ratio").id, "12:1", &step));

    EXPECT_EQ(knob, 200.0);
    EXPECT_EQ(step, 2.0);
}

TEST_F(Medium_ClapExtensions, ATextWithoutANumberIsNoValue)
{
    double value = 5.0;

    EXPECT_FALSE(params().text_to_value(plugin_, parameter("Attack").id, "fast", &value));

    EXPECT_EQ(value, 5.0);
}

TEST_F(Medium_ClapExtensions, TheStateIsWrittenWholeThroughAStreamThatTakesParts)
{
    std::string written;
    const clap_ostream_t stream{&written, &write_a_part};

    ASSERT_TRUE(state().save(plugin_, &stream));

    EXPECT_GT(written.size(), 100u);
    EXPECT_TRUE(load(written));
}

TEST_F(Medium_ClapExtensions, ATextThatIsNoPresetIsRefusedAndTheRigStays)
{
    EXPECT_FALSE(load("not a preset"));

    EXPECT_NE(parameter("Ratio").id, 0xFFFFFFFFu);
}
