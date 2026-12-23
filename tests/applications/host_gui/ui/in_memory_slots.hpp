/**************************************************************************/
/* in_memory_slots.hpp                                                    */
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
 * @file in_memory_slots.hpp
 * @brief Holds the settings of slots without a rig behind them.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <map>
#include <string>
#include <utility>

#include "slot_settings.hpp"

namespace TestSupport
{
    /// @brief Keeps every setting a view writes and returns it on the next read, 0 before that.
    class InMemorySlots final : public SlotSettings
    {
        public:
            /// @brief Adds a slot of a product.
            void add(ui::SlotId slot, std::string product)
            {
                products_[slot] = std::move(product);
            }

            std::string descriptor_id(ui::SlotId slot) const override
            {
                const auto found = products_.find(slot);
                return found != products_.end() ? found->second : std::string();
            }

            bool is_bypassed(ui::SlotId) const override
            {
                return false;
            }

            float get_parameter(ui::SlotId slot, const char* param_id) const override
            {
                const auto found = values_.find({slot, param_id});
                return found != values_.end() ? found->second : 0.0f;
            }

            void set_parameter(ui::SlotId slot, const char* param_id, float value) override
            {
                values_[{slot, param_id}] = value;
            }

        private:
            std::map<ui::SlotId, std::string> products_;
            std::map<std::pair<ui::SlotId, std::string>, float> values_;
    };
} // namespace TestSupport
