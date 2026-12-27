/**************************************************************************/
/* test_cabinet.cpp                                                       */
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
 * @file test_cabinet.cpp
 * @brief Tests how RigController installs a cabinet impulse response, keeps it across a preset and a
 * snapshot, and says why it refuses one.
 * @author Mustafa Garip
 */

#include <cstdint>
#include <numeric>
#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "rig_controller.hpp"
#include "applications/host_gui/rig_products_in_memory_files.hpp"
#include "applications/host_gui/rig_steps.hpp"
#include <SushiDSP/foundation/log_capture/log_capture.hpp>
#include <SushiDSP/nodes/cabinet/cabinet_design.hpp>

namespace
{
    /// @brief Holds the rigs the cabinet tests build, on the catalogue of the fixture, over files
    /// kept in memory.
    class Small_RigControllerCabinet : public TestSupport::RigProductsInMemoryFiles
    {
        protected:
            /// @brief Adds the impulse-response file the case installs.
            /// @return The file's path.
            const std::string& write_impulse()
            {
                std::vector<float> samples(64, 0.0f);
                samples[0] = 0.5f;
                ir_path_ = add_wav("impulse.wav", samples, 48000.0);
                return ir_path_;
            }

            /// @brief Returns a recipe of the impulse response the case installs.
            SushiDSP::CabinetDesign impulse()
            {
                return SushiDSP::cabinet_of(write_impulse());
            }

            /// @brief Installs the recipe on a slot.
            void install(RigController& controller, RigController::SlotId slot)
            {
                std::string reason;
                ASSERT_TRUE(controller.set_cabinet_design(slot, impulse(), reason)) << reason;
            }

            /// @brief Returns the path write_impulse() last added.
            const std::string& impulse_path() const noexcept
            {
                return ir_path_;
            }

        private:
            std::string ir_path_;
    };

    /// @brief Holds one product that hosts no cabinet.
    struct RefusalRow
    {
            const char* name;
            const char* descriptor_id;
    };

    /// @brief Holds the rigs the refusal rows build.
    class Small_RigControllerCabinetRefusal : public Small_RigControllerCabinet,
                                              public ::testing::WithParamInterface<RefusalRow>
    {
    };
} // namespace

TEST_F(Small_RigControllerCabinet, SaveAndLoadJsonRoundTripsTheCabinet)
{
    RigController original = rig({48000.0, 256, 1});
    TestSupport::append_slot(original, "sushidsp.jmc80");
    const RigController::SlotId cabinet = TestSupport::append_slot(original, "sushidsp.cabinet");
    install(original, cabinet);

    RigController reloaded = rig({48000.0, 256, 1});
    reloaded.load_rig_from_json(original.save_rig_to_json());

    const auto order = reloaded.slot_order();
    ASSERT_EQ(order.size(), 2u);
    EXPECT_EQ(reloaded.cabinet_design(order[1]), original.cabinet_design(cabinet));
    EXPECT_EQ(reloaded.cabinet_design(order[1]).responses[0].file, impulse_path());
}

TEST_F(Small_RigControllerCabinet, ACabinetWithoutAResponsePassesItsInputUnchanged)
{
    constexpr std::uint32_t K_FRAMES = 64;
    RigController controller = rig({48000.0, K_FRAMES, 1});
    TestSupport::append_slot(controller, "sushidsp.cabinet");
    std::vector<float> played(K_FRAMES);
    std::iota(played.begin(), played.end(), 1.0f);
    std::vector<float> heard(K_FRAMES, 0.0f);
    const float* inputs[1] = {played.data()};
    float* outputs[1] = {heard.data()};
    SushiDSP::ProcessContext context{outputs, inputs, K_FRAMES, 0.0};

    controller.active_graph()->process(context);

    EXPECT_EQ(heard, played);
}

TEST_P(Small_RigControllerCabinetRefusal, RefusesACabinetOnASlotThatHostsNone)
{
    RigController controller = rig({48000.0, 256, 1});
    const RigController::SlotId slot =
        TestSupport::append_slot(controller, GetParam().descriptor_id);

    std::string reason;

    EXPECT_FALSE(controller.set_cabinet_design(slot, impulse(), reason));

    EXPECT_TRUE(controller.cabinet_design(slot).responses.empty());
}

INSTANTIATE_TEST_SUITE_P(Rows, Small_RigControllerCabinetRefusal,
                         ::testing::Values(RefusalRow{"Amplifier", "sushidsp.amp5051"},
                                           RefusalRow{"Delay", "sushidsp.dt3"}),
                         [](const ::testing::TestParamInfo<RefusalRow>& info)
                         {
                             return std::string(info.param.name);
                         });

TEST_F(Small_RigControllerCabinet, SnapshotRestoreKeepsTheParameters)
{
    RigController controller = rig({48000.0, 64, 1});
    const RigController::SlotId amp = TestSupport::append_slot(controller, "sushidsp.jmc80");
    controller.set_parameter(amp, "preamp", 0.9f);
    const std::optional<RigController::SlotSnapshot> saved = controller.snapshot(amp);
    ASSERT_TRUE(saved.has_value());
    controller.remove(amp, false);

    const RigController::SlotId restored = controller.restore(*saved, false);
    controller.publish();

    EXPECT_EQ(controller.descriptor_id(restored), "sushidsp.jmc80");
    EXPECT_EQ(controller.get_parameter(restored, "preamp"), 0.9f);
}

TEST_F(Small_RigControllerCabinet, SnapshotRestoreKeepsTheCabinet)
{
    RigController controller = rig({48000.0, 64, 1});
    const RigController::SlotId cabinet = TestSupport::append_slot(controller, "sushidsp.cabinet");
    install(controller, cabinet);
    const std::optional<RigController::SlotSnapshot> saved = controller.snapshot(cabinet);
    ASSERT_TRUE(saved.has_value());
    controller.remove(cabinet, false);

    const RigController::SlotId restored = controller.restore(*saved, false);
    controller.publish();

    EXPECT_EQ(controller.cabinet_design(restored).responses[0].file, impulse_path());
}

TEST_F(Small_RigControllerCabinet, ACabinetOnANodeThatHostsNoneIsRefusedWithItsCause)
{
    RigController controller = rig({48000.0, 256, 1});
    const RigController::SlotId delay = TestSupport::append_slot(controller, "sushidsp.dt3");
    std::string reason;

    EXPECT_FALSE(controller.set_cabinet_design(delay, impulse(), reason));

    EXPECT_NE(reason.find("hosts no cabinet"), std::string::npos) << reason;
}

TEST_F(Small_RigControllerCabinet, ACabinetOnANodeThatHostsNoneWritesOneWarnNamingTheSlot)
{
    RigController controller = rig({48000.0, 256, 1});
    const RigController::SlotId delay = TestSupport::append_slot(controller, "sushidsp.dt3");
    std::string reason;

    SushiDSP::LogCapture capture;
    EXPECT_FALSE(controller.set_cabinet_design(delay, impulse(), reason));

    const std::vector<SushiDSP::CapturedLogLine> lines = capture.lines();
    ASSERT_EQ(lines.size(), 1u);
    EXPECT_EQ(lines[0].level, SushiLog::LogLevel::Warn);
    EXPECT_NE(lines[0].message.find("slot " + std::to_string(delay) + " (sushidsp.dt3)"),
              std::string::npos)
        << lines[0].message;
}

TEST_F(Small_RigControllerCabinet, ACabinetTheNodeTakesLeavesNoReasonAndNoRecord)
{
    RigController controller = rig({48000.0, 256, 1});
    const RigController::SlotId cabinet = TestSupport::append_slot(controller, "sushidsp.cabinet");
    std::string reason = "stale";

    SushiDSP::LogCapture capture;
    EXPECT_TRUE(controller.set_cabinet_design(cabinet, impulse(), reason));

    EXPECT_TRUE(reason.empty());
    EXPECT_TRUE(capture.lines().empty());
}
