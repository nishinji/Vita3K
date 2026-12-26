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

#include <kernel/thread/run_turns.h>

#include <limits>
#include <utility>

static constexpr auto MAX_RUN_TIME = std::chrono::milliseconds(300);
static constexpr auto MAX_CALL_TIME = std::chrono::milliseconds(50);
// The threads race if this ends too early, and it only helps with a thread that never makes a call
static constexpr auto MAX_GUEST_TIME = std::chrono::seconds(1);
static constexpr int LAST_PRIORITY = std::numeric_limits<int>::max();

void RunTurns::queue(SceUID thread_id, int priority, bool arrived) {
    Place place{ priority, arrivals, thread_id, arrived, Clock::now() };
    if (const auto old = places.find(thread_id); old != places.end() && old->second->priority == priority) {
        place.arrival = old->second->arrival;
        place.since = old->second->since;
    } else {
        ++arrivals;
    }
    leave_queue(thread_id);
    places[thread_id] = waiting.insert(place).first;
}

void RunTurns::leave_queue(SceUID thread_id) {
    if (const auto place = places.find(thread_id); place != places.end()) {
        waiting.erase(place->second);
        places.erase(place);
    }
}

void RunTurns::ready(SceUID thread_id, int priority) {
    if (!enabled)
        return;

    const std::lock_guard<std::mutex> lock(mutex);
    if (holder != thread_id && !places.contains(thread_id)) {
        queue(thread_id, priority, false);
        last_ready = Clock::now();
    }
}

void RunTurns::change_priority(SceUID thread_id, int priority) {
    if (!enabled)
        return;

    const std::lock_guard<std::mutex> lock(mutex);
    const auto place = places.find(thread_id);
    // A thread that lets the others go first keeps its place
    if (place == places.end() || place->second->priority == LAST_PRIORITY)
        return;
    queue(thread_id, priority, place->second->arrived);
    cv.notify_all();
}

void RunTurns::take(SceUID thread_id, int priority) {
    if (!enabled)
        return;

    const auto now = Clock::now();
    std::unique_lock<std::mutex> lock(mutex);
    const auto since = running_since.try_emplace(thread_id, now).first;
    const bool too_long = now - since->second > MAX_RUN_TIME;
    if (too_long)
        priority = LAST_PRIORITY;
    if (holder == thread_id) {
        const Clock::time_point call_start = std::exchange(last_change, now);
        in_guest = true;
        if (waiting.empty())
            return;
        // On the console the woken thread may be on another core, so a thread always gets a bit further
        // after a call that wakes one, also if another one goes first. The shell relies on it, it sets
        // a stop flag after the signal. This ends, since a thread is woken once until it runs.
        const Place &first = *waiting.begin();
        if (last_ready > call_start || (!too_long && first.priority >= priority))
            return;
        holder = 0;
        cv.notify_all();
    }

    queue(thread_id, priority, true);
    while (holder || waiting.begin()->thread_id != thread_id) {
        // Whoever has the turn, or goes first but isn't here yet, may wait on the host for something
        // that another thread has to do first
        const Clock::time_point deadline = holder ? last_change + (in_guest ? Clock::duration(MAX_GUEST_TIME) : MAX_CALL_TIME) : waiting.begin()->since + MAX_CALL_TIME;
        if (!holder && waiting.begin()->arrived) {
            // Not for good: the first thread takes the turn without a notify, and has a deadline then
            cv.wait_for(lock, MAX_CALL_TIME);
        } else if (Clock::now() < deadline) {
            cv.wait_until(lock, deadline);
        } else {
            if (holder)
                holder = 0;
            else
                leave_queue(waiting.begin()->thread_id);
            cv.notify_all();
        }
    }
    leave_queue(thread_id);
    holder = thread_id;
    in_guest = true;
    last_change = Clock::now();
    // The time in the queue isn't run time, and a thread that let the others go first starts over
    since->second = too_long ? last_change : since->second + (last_change - now);
}

void RunTurns::enter_call(SceUID thread_id) {
    if (!enabled)
        return;

    const std::lock_guard<std::mutex> lock(mutex);
    if (holder == thread_id) {
        in_guest = false;
        last_change = Clock::now();
        // The threads that wait for the turn wait for less time now
        if (!waiting.empty())
            cv.notify_all();
    }
}

void RunTurns::give(SceUID thread_id) {
    if (!enabled)
        return;

    const std::lock_guard<std::mutex> lock(mutex);
    running_since.erase(thread_id);
    leave_queue(thread_id);
    if (holder == thread_id)
        holder = 0;
    cv.notify_all();
}
