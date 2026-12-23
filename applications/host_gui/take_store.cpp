/**************************************************************************/
/* take_store.cpp                                                         */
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
 * @file take_store.cpp
 * @brief Implements the takes the clips of a session play.
 * @author Mustafa Garip & Sushi Systems
 */

#include "take_store.hpp"

#include <utility>

TakeStore::TakeStore(std::unique_ptr<TakeReader> reader, SushiDSP::TakeLibrary& library)
    : reader_(std::move(reader)), library_(library)
{

}

TakeStore::~TakeStore()
{
    keep_only({});
}

const StoredTake& TakeStore::need(const std::string& path)
{
    const auto [entry, is_new] = takes_.try_emplace(path);
    if (is_new)
    {
        reader_->request(path);
        poll();
    }
    return entry->second;
}

const StoredTake* TakeStore::find(const std::string& path) const
{
    const auto entry = takes_.find(path);
    return entry == takes_.end() ? nullptr : &entry->second;
}

bool TakeStore::poll()
{
    bool changed = false;
    for (ReadTake& read : reader_->collect())
    {
        const auto entry = takes_.find(read.path);
        // A file let go while it was read, or read twice, is dropped here.
        if (entry == takes_.end() || entry->second.state != TakeState::Reading)
        {
            continue;
        }
        StoredTake& stored = entry->second;
        stored.state = read.take != nullptr ? TakeState::Ready : TakeState::Missing;
        stored.problem = std::move(read.problem);
        stored.peaks = std::move(read.peaks);
        if (read.take != nullptr)
        {
            stored.take = library_.insert(std::move(read.take));
            library_.retain(stored.take);
        }
        changed = true;
    }
    return changed;
}

void TakeStore::keep_only(const std::set<std::string>& paths)
{
    for (auto entry = takes_.begin(); entry != takes_.end();)
    {
        if (paths.count(entry->first) != 0)
        {
            ++entry;
            continue;
        }
        library_.release(entry->second.take);
        entry = takes_.erase(entry);
    }
}
