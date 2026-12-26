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

#include <io/state.h>
#include <kernel/state.h>
#include <kernel/thread/thread_state.h>
#include <module/module.h>

#include "modules/module_parent.h"

#include <util/tracy.h>

TRACY_MODULE_NAME(SceIpmi);

EXPORT(int, _ZN4IPMI6Client10disconnectEv) {
    return UNIMPLEMENTED();
}

EXPORT(int, _ZN4IPMI6Client11getUserDataEv) {
    return UNIMPLEMENTED();
}

struct BufferInfo {
    Ptr<void> pBuffer;
    SceSize bufferSize;
    SceSize bufferWrittenSize; // size written by method
};

EXPORT(int, _ZN4IPMI6Client12tryGetResultEjPiPvPmm, unsigned int a1, int *a2, void *a3, unsigned long *a4, unsigned long a5) {
    return UNIMPLEMENTED();
}

EXPORT(int, _ZN4IPMI6Client12tryGetResultEjjPiPNS_10BufferInfoEj) {
    return UNIMPLEMENTED();
}

EXPORT(int, _ZN4IPMI6Client13pollEventFlagEjjjPj) {
    return UNIMPLEMENTED();
}

EXPORT(int, _ZN4IPMI6Client13waitEventFlagEjjjPjS1_, void *client, SceUInt32 index, SceUInt32 pattern, SceUInt32 mode, SceUInt32 *result, SceUInt32 *timeout) {
    TRACY_FUNC(_ZN4IPMI6Client13waitEventFlagEjjjPjS1_, client, index, pattern, mode, result, timeout);
    // No server sets a flag. The threads of the system shell wait for one in a loop, which must not keep the others from running.
    if (emuenv.io.is_system_shell()) {
        const SceInt32 error = emuenv.kernel.get_thread(thread_id)->delay_until(deadline_from(timeout), false);
        return error ? error : SCE_KERNEL_ERROR_WAIT_TIMEOUT;
    }
    return UNIMPLEMENTED();
}

EXPORT(int, _ZN4IPMI6Client16invokeSyncMethodEjPKNS_8DataInfoEjPiPNS_10BufferInfoEj) {
    return UNIMPLEMENTED();
}

EXPORT(int, _ZN4IPMI6Client16invokeSyncMethodEjPKvjPiPvPjj) {
    return UNIMPLEMENTED();
}

EXPORT(int, _ZN4IPMI6Client17invokeAsyncMethodEjPKNS_8DataInfoEjPjPKNS0_12EventNotifeeE) {
    return UNIMPLEMENTED();
}

EXPORT(int, _ZN4IPMI6Client17invokeAsyncMethodEjPKvjPiPKNS0_12EventNotifeeE) {
    return UNIMPLEMENTED();
}

EXPORT(int, _ZN4IPMI6Client19terminateConnectionEv) {
    return UNIMPLEMENTED();
}

// IPMI::Client::Config::estimateClientMemorySize()
EXPORT(int, _ZN4IPMI6Client6Config24estimateClientMemorySizeEv) {
    TRACY_FUNC(_ZN4IPMI6Client6Config24estimateClientMemorySizeEv);
    STUBBED("stubbed");
    return 0x100;
}

// IPMI::Client::create(IPMI::Client**, IPMI::Client::Config const*, void*, void*)
EXPORT(int, _ZN4IPMI6Client6createEPPS0_PKNS0_6ConfigEPvS6_, Ptr<void> *client, void const *config, Ptr<void> user_data, Ptr<void> client_memory) {
    TRACY_FUNC(_ZN4IPMI6Client6createEPPS0_PKNS0_6ConfigEPvS6_, client, config, user_data, client_memory);
    *client_memory.cast<Ptr<void>>().get(emuenv.mem) = get_client_vtable(emuenv.kernel, emuenv.mem);
    *client = client_memory;
    STUBBED("Stubed");
    return 0;
}

EXPORT(int, _ZN4IPMI6Client6getMsgEjPvPjjS2_) {
    return UNIMPLEMENTED();
}

EXPORT(int, _ZN4IPMI6Client7connectEPKvjPi, void *client, void const *params, SceSize params_size, SceInt32 *error) {
    TRACY_FUNC(_ZN4IPMI6Client7connectEPKvjPi, client, error);
    *error = 0;
    return UNIMPLEMENTED();
}

EXPORT(int, _ZN4IPMI6Client7destroyEv) {
    return UNIMPLEMENTED();
}

EXPORT(int, _ZN4IPMI6Client9tryGetMsgEjPvPmm) {
    return UNIMPLEMENTED();
}

EXPORT(int, _ZN4IPMI6ClientD1Ev) {
    return UNIMPLEMENTED();
}

// The virtual IPMI::Server::runEventLoop(void*, unsigned int), it takes requests until the server is stopped
EXPORT(int, _ZN4IPMI6Server12runEventLoopEPvj) {
    // Only one process runs at a time, so no client can connect
    STUBBED("No client can connect");
    return emuenv.kernel.get_thread(thread_id)->delay_until(Deadline::max(), false);
}

// IPMI::Server::Config::estimateServerMemorySize()
EXPORT(int, _ZN4IPMI6Server6Config24estimateServerMemorySizeEv) {
    TRACY_FUNC(_ZN4IPMI6Server6Config24estimateServerMemorySizeEv);
    STUBBED("stubbed");
    return 0x100;
}

// IPMI::Server::create(IPMI::Server**, IPMI::Server::Config const*, void*, void*)
EXPORT(int, _ZN4IPMI6Server6createEPPS0_PKNS0_6ConfigEPvS6_, Ptr<void> *server, void const *config, Ptr<void> user_data, Ptr<void> server_memory) {
    TRACY_FUNC(_ZN4IPMI6Server6createEPPS0_PKNS0_6ConfigEPvS6_, server, config, user_data, server_memory);
    STUBBED("No client can connect");
    *server_memory.cast<Ptr<void>>().get(emuenv.mem) = get_server_vtable(emuenv.kernel, emuenv.mem);
    *server = server_memory;
    return 0;
}

EXPORT(int, _ZN4IPMI6Server7destroyEv) {
    return 0;
}

EXPORT(int, SceIpmi_296D44D4) {
    return UNIMPLEMENTED();
}

EXPORT(int, SceIpmi_BC3A3031) {
    return UNIMPLEMENTED();
}

EXPORT(int, SceIpmi_2C6DB642) {
    return UNIMPLEMENTED();
}

EXPORT(int, SceIpmi_006EFA9D) {
    return UNIMPLEMENTED();
}
