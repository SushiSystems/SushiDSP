/**************************************************************************/
/* compile_linear_network.cpp                                             */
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
 * @file compile_linear_network.cpp
 * @brief Compiles linear_network.hpp and checks that no port is asked for a current.
 * @author Mustafa Garip & Sushi Systems
 */

#include <type_traits>

#include <SushiDSP/foundation/circuits/linear_network.hpp>

static_assert(std::is_same_v<SushiDSP::LinearNetwork<3>,
                             SushiDSP::SteppedNetwork<3, 0, SushiDSP::dk::LinearPort>>,
              "a linear network asks no port for a current");
