/**************************************************************************/
/* metered_node.hpp                                                       */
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
 * @file metered_node.hpp
 * @brief Declares the interface of a node that reports how loud it plays.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

namespace SushiDSP
{
    /// @brief A node that reports the peak of what it played, for a meter. A host discovers it with
    /// dynamic_cast<MeteredNode*> on an AudioNode.
    struct MeteredNode
    {
            virtual ~MeteredNode() = default;

            /// @brief Reads the largest magnitude played on any output channel since the previous
            /// call, and starts over. Control thread only; it never waits for the audio thread.
            virtual float take_peak() noexcept = 0;
    };
} // namespace SushiDSP
