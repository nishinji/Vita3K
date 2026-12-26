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

#include <kernel/types.h>
#include <module/module.h>

#include <util/tracy.h>

TRACY_MODULE_NAME(SceSblSsUpdateMgr);

struct SceSblUsSpkgInfo { // size is 0x10
    SceSize size;
    SceUInt32 version;
    SceUInt32 unk_08[2];
};

// The package of sa0, installed in the factory
constexpr SceInt32 SCE_SBL_US_SPKG_TYPE_MANUFACTURING = 23;

EXPORT(int, sceSblUsAllocateBuffer) {
    return UNIMPLEMENTED();
}

EXPORT(int, sceSblUsCheckSystemIntegrity) {
    return UNIMPLEMENTED();
}

EXPORT(int, sceSblUsExtractSpackage) {
    return UNIMPLEMENTED();
}

EXPORT(int, sceSblUsGetApplicableVersion) {
    return UNIMPLEMENTED();
}

EXPORT(int, sceSblUsGetExtractSpackage) {
    return UNIMPLEMENTED();
}

EXPORT(int, sceSblUsGetSpkgInfo, SceInt32 package_type, SceSblUsSpkgInfo *info) {
    TRACY_FUNC(sceSblUsGetSpkgInfo, package_type, info);
    if (!info)
        return RET_ERROR(SCE_KERNEL_ERROR_INVALID_ARGUMENT);
    *info = { .size = sizeof(*info) };
    // The system shell doesn't start with any other version of it
    if (package_type == SCE_SBL_US_SPKG_TYPE_MANUFACTURING)
        info->version = 0x01000010;
    else
        STUBBED("No version");
    return 0;
}

EXPORT(int, sceSblUsGetStatus) {
    return UNIMPLEMENTED();
}

EXPORT(int, sceSblUsGetUpdateMode) {
    return UNIMPLEMENTED();
}

EXPORT(int, sceSblUsInformUpdateFinished) {
    return UNIMPLEMENTED();
}

EXPORT(int, sceSblUsInformUpdateOngoing) {
    return UNIMPLEMENTED();
}

EXPORT(int, sceSblUsInformUpdateStarted) {
    return UNIMPLEMENTED();
}

EXPORT(int, sceSblUsInspectSpackage) {
    return UNIMPLEMENTED();
}

EXPORT(int, sceSblUsPowerControl) {
    return UNIMPLEMENTED();
}

EXPORT(int, sceSblUsReleaseBuffer) {
    return UNIMPLEMENTED();
}

EXPORT(int, sceSblUsSetSwInfoBin) {
    return UNIMPLEMENTED();
}

EXPORT(int, sceSblUsSetSwInfoInt) {
    return UNIMPLEMENTED();
}

EXPORT(int, sceSblUsSetSwInfoStr) {
    return UNIMPLEMENTED();
}

EXPORT(int, sceSblUsSetUpdateMode) {
    return UNIMPLEMENTED();
}

EXPORT(int, sceSblUsUpdateSpackage) {
    return UNIMPLEMENTED();
}

EXPORT(int, sceSblUsVerifyPup) {
    return UNIMPLEMENTED();
}

EXPORT(int, sceSblUsVerifyPupAdditionalSign) {
    return UNIMPLEMENTED();
}

EXPORT(int, sceSblUsVerifyPupHeader) {
    return UNIMPLEMENTED();
}

EXPORT(int, sceSblUsVerifyPupSegment) {
    return UNIMPLEMENTED();
}

EXPORT(int, sceSblUsVerifyPupSegmentById) {
    return UNIMPLEMENTED();
}

EXPORT(int, sceSblUsVerifyPupWatermark) {
    return UNIMPLEMENTED();
}
