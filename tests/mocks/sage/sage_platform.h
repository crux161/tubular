/* SPDX-License-Identifier: Apache-2.0 */
#ifndef TUBULAR_TEST_SAGE_PLATFORM_H
#define TUBULAR_TEST_SAGE_PLATFORM_H
#include <stddef.h>
#include <stdint.h>

/* Minimal contract fixture, checked against sibling SAGE headers during T0.
 * Never used by the production adapter target. */
typedef enum SageResult {
    SAGE_OK = 0, SAGE_ERR_ARGUMENT = -1, SAGE_ERR_LIMIT = -2,
    SAGE_ERR_NOMEM = -3, SAGE_ERR_INVALID_ENTITY = -4,
    SAGE_ERR_NOT_FOUND = -5, SAGE_ERR_BUSY = -6, SAGE_ERR_RENDER = -7,
    SAGE_ERR_PHYSICS = -8, SAGE_ERR_AUDIO = -9, SAGE_ERR_UNSUPPORTED = -10
} SageResult;
typedef struct SageAllocator {
    void* (*alloc)(size_t size, void* user_data);
    void* (*realloc)(void* ptr, size_t size, void* user_data);
    void (*free)(void* ptr, void* user_data);
    void* user_data;
} SageAllocator;
typedef struct SageVfs {
    const unsigned char* data;
    size_t size;
    SageResult result;
} SageVfs;
typedef struct SageJobPool { unsigned calls; SageResult result; } SageJobPool;
typedef void (*SageParallelForFn)(uint32_t, uint32_t, uint32_t, void*);
typedef enum SageLogLevel {
    SAGE_LOG_TRACE, SAGE_LOG_DEBUG, SAGE_LOG_INFO, SAGE_LOG_WARN,
    SAGE_LOG_ERROR, SAGE_LOG_OFF
} SageLogLevel;
SageResult sage_vfs_size(const SageVfs*, const char*, size_t*);
SageResult sage_vfs_read_range(const SageVfs*, const char*, size_t, void*, size_t, size_t*);
SageResult sage_jobs_parallel_for(SageJobPool*, uint32_t, uint32_t, SageParallelForFn, void*);
void sage_log(SageLogLevel, const char*, const char*);
#endif
