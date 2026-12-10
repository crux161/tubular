/* SPDX-License-Identifier: Apache-2.0 */
#ifndef TUBULAR_SAGE_H
#define TUBULAR_SAGE_H

#include <tubular/core.h>
#include <sage/sage_platform.h>

#ifdef __cplusplus
extern "C" {
#endif

/* All SAGE types stay in this opt-in adapter, outside runtime module headers.
 * The allocator callbacks/user pointer are copied; no SAGE default is selected. */
TubularAllocator tubular_sage_allocator(const SageAllocator* allocator);

/* A borrowed binding to one VFS path. Keep context, VFS and path alive for the
 * lifetime of the returned IO vtable; core never destroys the VFS. */
typedef struct TubularSageIo {
    const SageVfs* vfs;
    const char* path;
} TubularSageIo;
TubularIo tubular_sage_io(TubularSageIo* context);
TubularJobs tubular_sage_jobs(SageJobPool* pool);
TubularLog tubular_sage_log(TubularLogLevel min_level);

#ifdef __cplusplus
}
#endif
#endif
