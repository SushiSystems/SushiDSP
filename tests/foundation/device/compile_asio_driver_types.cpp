/**************************************************************************/
/* compile_asio_driver_types.cpp                                          */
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
 * @file compile_asio_driver_types.cpp
 * @brief Checks the values an ASIO driver exchanges with its host.
 * @author Mustafa Garip
 */

#include <cstdint>
#include <type_traits>

#include <SushiDSP/foundation/device/asio_driver_types.hpp>

static_assert(sizeof(SushiDSP::AsioStatus) == sizeof(std::int32_t), "a driver's error code is 32 bits wide");
static_assert(sizeof(SushiDSP::AsioSampleType) == sizeof(std::int32_t), "a driver's sample type is 32 bits wide");
static_assert(std::is_trivially_copyable_v<SushiDSP::AsioDoubleBuffer>, "the audio thread copies no ownership");
