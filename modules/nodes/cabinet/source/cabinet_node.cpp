/**************************************************************************/
/* cabinet_node.cpp                                                       */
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
 * @file cabinet_node.cpp
 * @brief Implements the standalone cabinet impulse-response convolver node.
 * @author Mustafa Garip
 */

#include <SushiDSP/nodes/cabinet/cabinet_node.hpp>

#include <algorithm>
#include <memory>
#include <utility>

namespace SushiDSP
{
    CabinetNode::CabinetNode() : log_(&default_log_)
    {
    }

    CabinetNode::CabinetNode(CabinetLog& log) : log_(&log)
    {
    }

    void CabinetNode::prepare(const PrepareInfo& info)
    {
        sample_rate_ = info.sample_rate;
        convolver_ = std::make_unique<CabinetConvolver>(sample_rate_);
        excursion_ = std::make_unique<SpeakerExcursion>(sample_rate_);
        excursion_->publish(speaker_);
        if (!response_.samples.empty())
        {
            // A response read at another rate is refused here as set_cabinet() refuses it.
            static_cast<void>(set_cabinet(std::move(response_)));
        }
    }

    void CabinetNode::process(ProcessContext& context)
    {
        const float* const input = context.inputs != nullptr ? context.inputs[0] : nullptr;
        float* const output = context.outputs[0];
        if (input == nullptr)
        {
            std::fill_n(output, context.frames, 0.0f);
            return;
        }
        if (has_cabinet())
        {
            excursion_->process(input, output, context.frames);
            convolver_->process(output, output, context.frames);
            return;
        }
        std::copy_n(input, context.frames, output);
    }

    PortLayout CabinetNode::ports() const
    {
        return {1, 1};
    }

    void CabinetNode::reset()
    {
        if (convolver_ != nullptr)
        {
            convolver_->reset();
            excursion_->reset();
        }
    }

    float CabinetNode::get_parameter(const char*) const
    {
        return 0.0f;
    }
    void CabinetNode::set_parameter_for_control_thread(const char*, float)
    {
    }

    std::uint32_t CabinetNode::latency_samples() const
    {
        return has_cabinet() ? convolver_->latency_samples() : 0;
    }

    const char* CabinetNode::type_id() const
    {
        return "sushidsp.cabinet";
    }

    CabinetStatus CabinetNode::set_cabinet(Ir impulse_response)
    {
        const std::size_t length = impulse_response.samples.size();
        const double rate = impulse_response.sample_rate;
        const auto refuse = [this, length, rate](CabinetRefusalCause cause, CabinetStatus status)
        {
            log_->report_refusal({cause, length, rate, sample_rate_});
            return status;
        };
        if (length == 0)
        {
            return refuse(CabinetRefusalCause::EmptyImpulseResponse,
                          CabinetStatus::EmptyImpulseResponse);
        }
        if (convolver_ == nullptr)
        {
            return refuse(CabinetRefusalCause::NotPrepared, CabinetStatus::NotPrepared);
        }
        if (rate != sample_rate_)
        {
            return refuse(CabinetRefusalCause::SampleRateMismatch,
                          CabinetStatus::SampleRateMismatch);
        }
        if (length > CabinetConvolver::longest_response(sample_rate_))
        {
            return refuse(CabinetRefusalCause::ImpulseResponseTooLong,
                          CabinetStatus::ImpulseResponseTooLong);
        }
        response_ = std::move(impulse_response);
        convolver_->publish(response_.samples);
        return CabinetStatus::Installed;
    }

    void CabinetNode::reclaim_cabinets()
    {
        if (convolver_ != nullptr)
        {
            convolver_->reclaim();
            excursion_->reclaim();
        }
    }

    void CabinetNode::set_speaker(const std::optional<SpeakerMotion>& motion)
    {
        speaker_ = motion;
        if (excursion_ != nullptr)
        {
            excursion_->publish(speaker_);
        }
    }

    bool CabinetNode::has_cabinet() const
    {
        return convolver_ != nullptr && convolver_->has_response();
    }

    namespace
    {
        std::unique_ptr<AudioNode> make_cabinet(const PrepareInfo&)
        {
            return std::make_unique<CabinetNode>();
        }
    } // namespace

    const NodeDescriptor& cabinet_descriptor()
    {
        static const NodeDescriptor descriptor{
            "sushidsp.cabinet", "Cabinet", nullptr, 0, PortLayout{1, 1}, &make_cabinet,
        };
        return descriptor;
    }
} // namespace SushiDSP
