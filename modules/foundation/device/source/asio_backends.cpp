/**************************************************************************/
/* asio_backends.cpp                                                      */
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
 * @file asio_backends.cpp
 * @brief Lists the ASIO libraries this build speaks through.
 * @author Mustafa Garip
 */

#include <SushiDSP/foundation/device/asio_backends.hpp>

#if defined(SUSHIDSP_HAVE_CWASIO)
#include "cwasio_backend.hpp"
#endif

#if defined(SUSHIDSP_HAVE_STEINBERG_ASIO)
#include "steinberg_asio_backend.hpp"
#endif

namespace SushiDSP
{
    std::vector<std::unique_ptr<AsioBackend>> make_asio_backends()
    {
        std::vector<std::unique_ptr<AsioBackend>> backends;
#if defined(SUSHIDSP_HAVE_CWASIO)
        backends.push_back(std::make_unique<CwAsioBackend>());
#endif
#if defined(SUSHIDSP_HAVE_STEINBERG_ASIO)
        backends.push_back(std::make_unique<SteinbergAsioBackend>());
#endif
        return backends;
    }
} // namespace SushiDSP
