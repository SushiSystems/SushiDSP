/**************************************************************************/
/* cabinet_node.hpp                                                       */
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
 * @file cabinet_node.hpp
 * @brief Declares the standalone cabinet impulse-response convolver node.
 * @author Mustafa Garip
 */

#pragma once

#include <cstdint>
#include <memory>
#include <optional>

#include <SushiDSP/foundation/core/audio_node.hpp>
#include <SushiDSP/foundation/core/cabinet_host.hpp>
#include <SushiDSP/foundation/core/node_descriptor.hpp>
#include <SushiDSP/foundation/io/ir.hpp>
#include <SushiDSP/nodes/cabinet/cabinet_convolver.hpp>
#include <SushiDSP/nodes/cabinet/cabinet_log.hpp>
#include <SushiDSP/nodes/cabinet/speaker_excursion.hpp>
#include <SushiDSP/nodes/cabinet/speaker_host.hpp>
#include <SushiDSP/nodes/cabinet/speaker_motion.hpp>
#include <SushiDSP/nodes/cabinet/sushilog_cabinet_log.hpp>

namespace SushiDSP
{
    /// @brief A standalone cabinet impulse-response convolver. Mono in, mono out; a
    /// passthrough until set_cabinet() installs an impulse response. A speaker given with
    /// set_speaker() is driven ahead of the response.
    class CabinetNode : public AudioNode, public CabinetHost, public SpeakerHost
    {
        public:
            /// @brief Makes a node that reports its refusals as SushiLog records.
            CabinetNode();

            /// @brief Makes a node that reports its refusals to @p log, which must outlive it.
            explicit CabinetNode(CabinetLog& log);

            void prepare(const PrepareInfo& info) override;
            void process(ProcessContext& context) override;
            PortLayout ports() const override;
            void reset() override;
            float get_parameter(const char* id) const override;
            void set_parameter_for_control_thread(const char* id, float value) override;
            std::uint32_t latency_samples() const override;

            /// @brief This node's registered type id.
            /// @return "sushidsp.cabinet".
            const char* type_id() const override;

            CabinetStatus set_cabinet(Ir impulse_response) override;
            void reclaim_cabinets() override;
            bool has_cabinet() const override;

            void set_speaker(const std::optional<SpeakerMotion>& motion) override;

        private:
            double sample_rate_ = 48000.0;
            /// @brief The response in place, kept for the convolver the next prepare() makes.
            Ir response_;
            /// @brief The convolution, or null until prepare().
            std::unique_ptr<CabinetConvolver> convolver_;
            /// @brief The speaker in place, kept for the excursion the next prepare() makes.
            std::optional<SpeakerMotion> speaker_;
            /// @brief The speaker's motor ahead of the convolution, or null until prepare().
            std::unique_ptr<SpeakerExcursion> excursion_;
            /// @brief The log a default-constructed node reports to.
            SushiLogCabinetLog default_log_;
            /// @brief Where refusals go: default_log_ or the log the caller gave.
            CabinetLog* log_;
    };

    /// @brief The cabinet's product registration entry point.
    /// @return The static NodeDescriptor for "sushidsp.cabinet".
    const NodeDescriptor& cabinet_descriptor();
} // namespace SushiDSP
