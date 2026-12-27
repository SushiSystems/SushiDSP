/**************************************************************************/
/* response_curve.hpp                                                     */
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
 * @file response_curve.hpp
 * @brief Declares the level of an impulse response over the frequencies a person hears.
 * @author Mustafa Garip
 */

#pragma once

#include <cstddef>
#include <vector>

#include <SushiDSP/foundation/io/ir.hpp>

/// @brief Holds the ends of a response's curve, in Hz.
inline constexpr double K_CURVE_LOW_HZ = 20.0;
inline constexpr double K_CURVE_HIGH_HZ = 20000.0;

/// @brief Computes a response's level at points spread evenly over the octaves, each the average
/// over the frequencies nearest to it.
/// @return The levels in decibels from K_CURVE_LOW_HZ to K_CURVE_HIGH_HZ; -120 for silence.
std::vector<float> response_curve(const SushiDSP::Ir& response, std::size_t points);
