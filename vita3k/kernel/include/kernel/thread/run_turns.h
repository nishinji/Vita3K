// Vita3K emulator project
// Copyright (C) 2026 Vita3K team
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License along
// with this program; if not, write to the Free Software Foundation, Inc.,
// 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.

#pragma once

#include <util/types.h>

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <map>
#include <mutex>
#include <set>
#include <tuple>

// Lets one guest thread run at a time, the one with the highest priority first, like the threads
// of one core do
class RunTurns {
public:
    // Without it every thread runs at once. Only changed while no guest thread is there.
    bool enabled = false;

    // Queues a thread that was started or whose wait ended, before its host thread gets to take. So a
    // thread with a lower priority that woke it lets it run at its next call.
    void ready(SceUID thread_id, int priority);
    // Moves a queued thread to the place of its new priority
    void change_priority(SceUID thread_id, int priority);
    // Takes the turn, or keeps it unless a thread with a higher priority (a lower value) waits for it.
    // A thread that didn't block for long lets every other thread go first. It may poll a call that
    // the emulator doesn't implement, and would keep the threads below it from running for good.
    void take(SceUID thread_id, int priority);
    // The thread stopped running guest code. It keeps the turn in a call, but loses it if the call
    // takes long, since it may wait on the host for something another thread has to do first.
    void enter_call(SceUID thread_id);
    // Lets the other threads run, before the thread blocks or ends
    void give(SceUID thread_id);

private:
    using Clock = std::chrono::steady_clock;

    struct Place {
        int priority;
        uint64_t arrival;
        SceUID thread_id;
        // Whether the thread is in take
        bool arrived;
        Clock::time_point since;

        bool operator<(const Place &other) const {
            return std::tie(priority, arrival) < std::tie(other.priority, other.arrival);
        }
    };

    // Called with the mutex held
    void queue(SceUID thread_id, int priority, bool arrived);
    void leave_queue(SceUID thread_id);

    std::mutex mutex;
    std::condition_variable cv;
    // The thread that has the turn, or 0
    SceUID holder = 0;
    // Whether the holder runs guest code, and since when it does or doesn't
    bool in_guest = false;
    Clock::time_point last_change;
    // When a thread was last queued by ready
    Clock::time_point last_ready;
    std::set<Place> waiting;
    std::map<SceUID, std::set<Place>::iterator> places;
    uint64_t arrivals = 0;
    // When each thread first took the turn since it last blocked, moved on by the time it queued since
    std::map<SceUID, Clock::time_point> running_since;
};
