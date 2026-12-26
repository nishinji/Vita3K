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

#include "../SceDisplay/SceDisplay.h"
#include <module/module.h>

#include <gxm/types.h>

#include <kernel/memory.h>
#include <kernel/state.h>

#include <util/tracy.h>

TRACY_MODULE_NAME(SceSharedFB);

typedef struct SceSharedFbInfo { // size is 0x58
    Ptr<void> base1; // cdram base
    int memsize;
    Ptr<void> base2; // cdram base
    int unk_0C;
    Ptr<void> unk_10;
    int unk_14;
    int unk_18;
    int unk_1C;
    int unk_20;
    int pitch; // 960
    int width; // 960
    int height; // 544
    SceGxmColorFormat color_format; // SCE_GXM_COLOR_FORMAT_U8U8U8U8_ABGR
    int curbuf;
    int unk_38;
    int unk_3C;
    int unk_40;
    int unk_44;
    int vsync;
    int unk_4C;
    int unk_50;
    int unk_54;
} SceSharedFbInfo;

struct SceSharedFbCreateParam { // size is 0x18
    SceSize memsize;
    SceUInt32 unk_04;
    SceUInt32 unk_08[4];
};

struct SharedFbState {
    // The framebuffer of an app that draws into the one of the system shell
    SceSharedFbInfo info;
    // The framebuffer the system shell created. Only one app runs at a time, so nothing else opens it.
    MemBlockRef shell_block;
};

constexpr SceInt32 SCE_SHAREDFB_ERROR_NO_PORT = static_cast<SceInt32>(0x80200002);
constexpr SceInt32 SCE_SHAREDFB_ERROR_NOT_REGISTERED = static_cast<SceInt32>(0x80200004);
constexpr SceInt32 SCE_SHAREDFB_ERROR_INVALID_STATE = static_cast<SceInt32>(0x80200006);
constexpr SceInt32 SCE_SHAREDFB_ERROR_INVALID_PARAMETER = static_cast<SceInt32>(0x80200007);

LIBRARY_INIT(SceSharedFb) {
    emuenv.kernel.obj_store.create<SharedFbState>();
}

EXPORT(int, _sceSharedFbOpen, int smth) {
    TRACY_FUNC(_sceSharedFbOpen, smth);
    STUBBED("Gives the app a framebuffer of its own");
    SharedFbState *state = emuenv.kernel.obj_store.get<SharedFbState>();
    if (state->info.memsize == 0) {
        // enough memory for 2 956x544 buffers
        constexpr uint32_t alloc_size = 4 * 1024 * 512 * 2;
        Ptr<uint8_t> data = Ptr<uint8_t>(alloc(emuenv.mem, alloc_size, "sharedFB"));
        state->info = SceSharedFbInfo{
            .base1 = data,
            .memsize = alloc_size,
            .base2 = data + alloc_size / 2,
            .pitch = 960,
            .width = 960,
            .height = 544,
            .color_format = SCE_GXM_COLOR_FORMAT_U8U8U8U8_ABGR,
            .curbuf = 1,
        };
    }
    return 1;
}

EXPORT(int, sceSharedFbBegin, int id, SceSharedFbInfo *info) {
    TRACY_FUNC(sceSharedFbBegin, id, info);
    SharedFbState *state = emuenv.kernel.obj_store.get<SharedFbState>();
    state->info.curbuf = 1;
    *info = state->info;
    return 0;
}

EXPORT(int, sceSharedFbClose) {
    return UNIMPLEMENTED();
}

EXPORT(SceUID, sceSharedFbCreate, SceInt32 index, const SceSharedFbCreateParam *param) {
    TRACY_FUNC(sceSharedFbCreate, index, param);
    if (index < 0 || !param || !param->memsize)
        return RET_ERROR(SCE_SHAREDFB_ERROR_INVALID_PARAMETER);
    SharedFbState *state = emuenv.kernel.obj_store.get<SharedFbState>();
    if (state->shell_block)
        return RET_ERROR(SCE_SHAREDFB_ERROR_NO_PORT);
    // The GPU draws into it, so it has to be a memory block
    auto &sysmem = *emuenv.kernel.obj_store.get<SysmemState>();
    const auto block = alloc_block(emuenv.mem, sysmem, "SceSharedFb", *find_type_info(SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW), param->memsize, {});
    if (!block)
        return RET_ERROR(block.error());
    if (const SceInt32 error = open_block(emuenv.kernel, sysmem, *block)) {
        free_block(emuenv.mem, sysmem, *block);
        return RET_ERROR(error);
    }
    state->shell_block = *block;
    return (*block)->uid;
}

EXPORT(int, sceSharedFbDelete, SceUID id) {
    TRACY_FUNC(sceSharedFbDelete, id);
    SharedFbState *state = emuenv.kernel.obj_store.get<SharedFbState>();
    if (!state->shell_block || state->shell_block->uid != id)
        return RET_ERROR(SCE_SHAREDFB_ERROR_NOT_REGISTERED);
    state->shell_block = nullptr;
    return free_block_by_uid(emuenv.kernel, emuenv.mem, *emuenv.kernel.obj_store.get<SysmemState>(), id, thread_id);
}

EXPORT(int, sceSharedFbEnd) {
    TRACY_FUNC(sceSharedFbEnd);
    SharedFbState *state = emuenv.kernel.obj_store.get<SharedFbState>();
    Ptr<void> data = (state->info.curbuf == 0) ? state->info.base2 : state->info.base1;
    // tell the display a new buffer is ready
    SceDisplayFrameBuf frame_buf{
        .size = sizeof(SceDisplayFrameBuf),
        .base = data,
        .pitch = 960,
        .width = 960,
        .height = 544
    };
    return CALL_EXPORT(_sceDisplaySetFrameBuf, &frame_buf, SCE_DISPLAY_SETBUF_NEXTFRAME, nullptr);
}

EXPORT(int, sceSharedFbGetInfo, int id, SceSharedFbInfo *info) {
    TRACY_FUNC(sceSharedFbGetInfo, id, info);
    SharedFbState *state = emuenv.kernel.obj_store.get<SharedFbState>();
    if (state->shell_block && state->shell_block->uid == id) {
        *info = { .base1 = Ptr<void>(state->shell_block->vbase), .memsize = static_cast<int>(state->shell_block->size) };
        return 0;
    }
    *info = state->info;
    return 0;
}

EXPORT(int, sceSharedFbGetRenderingInfo, SceUID pid) {
    TRACY_FUNC(sceSharedFbGetRenderingInfo, pid);
    return SCE_SHAREDFB_ERROR_NOT_REGISTERED;
}

EXPORT(int, sceSharedFbGetShellRenderPort) {
    TRACY_FUNC(sceSharedFbGetShellRenderPort);
    return 0;
}

EXPORT(int, sceSharedFbUpdateProcess) {
    TRACY_FUNC(sceSharedFbUpdateProcess);
    // No app draws into the framebuffer of the shell
    return SCE_SHAREDFB_ERROR_INVALID_STATE;
}

EXPORT(int, sceSharedFbUpdateProcessBegin, SceUID id, Ptr<const void> info, SceUInt32 *process_count) {
    TRACY_FUNC(sceSharedFbUpdateProcessBegin, id, info, process_count);
    if (!info || !process_count)
        return RET_ERROR(SCE_SHAREDFB_ERROR_INVALID_PARAMETER);
    SharedFbState *state = emuenv.kernel.obj_store.get<SharedFbState>();
    if (!state->shell_block || state->shell_block->uid != id)
        return RET_ERROR(SCE_SHAREDFB_ERROR_NOT_REGISTERED);
    *process_count = 0;
    return 0;
}

EXPORT(int, sceSharedFbUpdateProcessEnd) {
    TRACY_FUNC(sceSharedFbUpdateProcessEnd);
    return 0;
}
