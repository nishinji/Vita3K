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

#include <renderer/gl/types.h>

#include <condition_variable>
#include <cstdint>
#include <deque>
#include <future>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

namespace renderer::gl {

// Links programs on a thread that has its own GL context, sharing nothing with the render
// context. The render thread loads the binary of each program linked there, which is much
// cheaper than linking it again: AMD still takes most of the time of a link to link the same
// sources once they are in its shader cache. Where there is no binary, the render thread links them.
// Some drivers (AMD) advertise GL_ARB_parallel_shader_compile but still link on the thread that
// queries the result, and a shared context would serialize with the render context.
class CompileWorker {
public:
    struct Job {
        uint64_t id;
        std::shared_ptr<const ShaderTranslation> frag;
        std::shared_ptr<const ShaderTranslation> vert;
        bool spirv;
    };

    struct Done {
        uint64_t id;
        // the program linked by the worker, empty if the driver gave none
        GLenum binary_format = 0;
        std::vector<uint8_t> binary;
    };

    // Must be called with the render context current. Returns null where this is not supported.
    static std::unique_ptr<CompileWorker> create();
    ~CompileWorker();

    void submit(Job job);
    // The jobs done since the last call
    std::vector<Done> take_done();

private:
    CompileWorker() = default;
    void run(void *context_info, std::promise<bool> started);

    std::mutex mutex;
    std::condition_variable cond;
    std::deque<Job> jobs;
    std::vector<Done> done;
    std::vector<std::thread> threads;
    bool abort = false;
};

} // namespace renderer::gl
