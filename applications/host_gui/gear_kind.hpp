/**************************************************************************/
/* gear_kind.hpp                                                          */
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
 * @file gear_kind.hpp
 * @brief Declares the kinds of gear a rig's stages tell apart.
 * @author Mustafa Garip & Sushi Systems
 */

#pragma once

#include <cstdint>
#include <string>

/// @brief Names what a piece of gear is to the rig, which decides the stages that take it.
enum class GearKind : std::uint8_t
{
    Pedal,     /**< A pedal. */
    Rack,      /**< A rack unit. */
    Amplifier, /**< An amplifier head. */
    Cabinet,   /**< A speaker cabinet. */
    Hidden     /**< A routing or room element no one places by hand. */
};

/// @brief Tells whether gear of a kind goes into the chain's effect places.
bool is_effect(GearKind kind) noexcept;

/// @brief Tells whether gear of one kind can take the place of gear of the other.
bool is_exchangeable(GearKind first, GearKind second) noexcept;

/// @brief Reads a gear's kind from its role in the node registry.
/// @param descriptor_id The node type's id.
/// @return The kind; Pedal for an id the registry does not hold, so a preset's missing gear keeps
/// its place in the chain.
GearKind gear_kind_of(const std::string& descriptor_id);

/// @brief Tells whether a product is blank gear, whose knobs belong to a person's code.
/// @param descriptor_id The node type's id.
bool is_blank_gear(const std::string& descriptor_id);
