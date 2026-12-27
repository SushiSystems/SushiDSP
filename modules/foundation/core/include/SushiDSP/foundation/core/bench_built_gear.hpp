/**************************************************************************/
/* bench_built_gear.hpp                                                   */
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
 * @file bench_built_gear.hpp
 * @brief Declares what every node that is built on a bench keeps.
 * @author Mustafa Garip
 */

#pragma once

#include <atomic>
#include <memory>
#include <utility>
#include <vector>

#include <SushiDSP/foundation/core/modifiable_gear.hpp>
#include <SushiDSP/foundation/core/part_bench.hpp>

namespace SushiDSP
{
    /// @brief Keeps a node's changes until it is built, and what its bench noted from then on.
    class BenchBuiltGear : public ModifiableGear
    {
        public:
            void modify(GearModification modification) override
            {
                modification_ = std::move(modification);
            }

            const std::vector<Part>& parts() const final
            {
                return parts_;
            }

            const std::vector<GearSocket>& sockets() const final
            {
                return sockets_;
            }

            bool has_stopped_program() const final
            {
                return stopped_ != nullptr && stopped_->load(std::memory_order_relaxed);
            }

        protected:
            /// @brief Reads the changes the node is to be built with.
            const GearModification& modification() const noexcept
            {
                return modification_;
            }

            /// @brief Takes over what a bench noted while the node was built on it.
            /// @tparam Bench Has parts(), a PartBench; sockets(); and stopped(), a program's flag.
            template <typename Bench> void adopt(Bench& bench)
            {
                parts_ = bench.parts().parts();
                sockets_ = bench.sockets();
                stopped_ = bench.stopped();
            }

        private:
            /// @brief Holds what differs from the stock gear.
            GearModification modification_;

            /// @brief Holds the parts, in the order they were fitted.
            std::vector<Part> parts_;

            /// @brief Holds the sockets, in the order they were asked for.
            std::vector<GearSocket> sockets_;

            /// @brief Holds the flag a program that breaks off sets.
            std::shared_ptr<const std::atomic<bool>> stopped_;
    };
} // namespace SushiDSP
