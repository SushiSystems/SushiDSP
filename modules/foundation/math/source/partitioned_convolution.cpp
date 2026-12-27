/**************************************************************************/
/* partitioned_convolution.cpp                                            */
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
 * @file partitioned_convolution.cpp
 * @brief Implements uniform-partitioned FFT convolution over the shared spectra.
 * @author Mustafa Garip
 */

#include <SushiDSP/foundation/math/partitioned_convolution.hpp>

namespace SushiDSP
{
    PartitionedConvolution::PartitionedConvolution(std::uint32_t partition_size,
                                                   const float* impulse_response,
                                                   std::uint32_t impulse_length)
        : response_(partition_size, impulse_response, impulse_length),
          past_(partition_size, response_.partition_count())
    {
    }

    void PartitionedConvolution::process(const float* input, float* output)
    {
        past_.push(input);
        past_.convolve(response_, output);
    }

    std::uint32_t PartitionedConvolution::partition_size() const
    {
        return response_.partition_size();
    }

    std::uint32_t PartitionedConvolution::partition_count() const
    {
        return response_.partition_count();
    }

    void PartitionedConvolution::reset()
    {
        past_.reset();
    }

    std::uint32_t PartitionedConvolution::partition_size_for(double sample_rate)
    {
        return sample_rate > 50000.0 ? 256u : 128u;
    }
} // namespace SushiDSP
