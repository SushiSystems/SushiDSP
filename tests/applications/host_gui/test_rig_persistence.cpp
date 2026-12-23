/**************************************************************************/
/* test_rig_persistence.cpp                                               */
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
 * @file test_rig_persistence.cpp
 * @brief Checks that a refused preset changes neither the rig nor the timeline.
 * @author Mustafa Garip & Sushi Systems
 */

#include <exception>
#include <string>

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include "applications/host_gui/rig_products.hpp"
#include "rig_persistence.hpp"

namespace
{
    constexpr const char* K_PEDAL = "sushidsp.tubedreamer";

    /// @brief Holds a rig of one pedal on a timeline at 97 beats a minute.
    class Small_RigPersistence : public TestSupport::RigProducts
    {
        protected:
            Small_RigPersistence()
                : graph_(info_, {}, catalogue()), timeline_(info_),
                  persistence_(info_, graph_, timeline_, catalogue())
            {
                graph_.append(K_PEDAL);
                timeline_.musical_clock().set_tempo(97.0);
            }

            const SushiDSP::PrepareInfo info_{48000.0, 64, 1};
            SlotGraph graph_;
            SessionTimeline timeline_;
            RigPersistence persistence_;
    };
} // namespace

TEST_F(Small_RigPersistence, ALoadedDocumentWritesTheSameDocumentAgain)
{
    const std::string written = persistence_.save_to_json();

    persistence_.load_from_json(written);

    EXPECT_EQ(persistence_.save_to_json(), written);
}

TEST_F(Small_RigPersistence, AMalformedTimelineLeavesTheRigAsItWas)
{
    nlohmann::json document = nlohmann::json::parse(persistence_.save_to_json());
    document["nodes"] = nlohmann::json::array();
    document["edges"] = nlohmann::json::array();
    document["tracks"] = {{{"index", "first"}}};

    EXPECT_THROW(persistence_.load_from_json(document.dump()), std::exception);

    EXPECT_EQ(graph_.slot_order().size(), 1u);
    EXPECT_EQ(timeline_.musical_clock().beats_per_minute(), 97.0);
}
