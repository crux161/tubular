/* SPDX-License-Identifier: Apache-2.0 */
#ifndef TUBULAR_CORE_H
#define TUBULAR_CORE_H

#include <stddef.h>
#include <stdint.h>
#include <tubular/tubular_config.h>

#define TUBULAR_VERSION "0.1.0"
#define TUBULAR_VERSION_MAJOR 0
#define TUBULAR_VERSION_MINOR 1
#define TUBULAR_VERSION_PATCH 0
#define TUBULAR_ABI_VERSION 1u

#ifdef __cplusplus
extern "C" {
#endif

typedef enum TubularResult {
    TUBULAR_OK = 0,
    TUBULAR_ERROR_ARGUMENT = -1,
    TUBULAR_ERROR_LIMIT = -2,
    TUBULAR_ERROR_MEMORY = -3,
    TUBULAR_ERROR_IO = -4,
    TUBULAR_ERROR_NOT_FOUND = -5,
    TUBULAR_ERROR_BUSY = -6,
    TUBULAR_ERROR_UNSUPPORTED = -7,
    TUBULAR_ERROR_EOF = -8
} TubularResult;

const char* tubular_core_result_string(TubularResult result);

/* No default heap. Callbacks must provide ordinary C allocation alignment.
 * realloc failure preserves the old block. The caller keeps the vtable and
 * user data alive for every operation, and supplies thread safety if needed. */
typedef struct TubularAllocator {
    void* (*alloc)(size_t size, void* user);
    void* (*realloc)(void* ptr, size_t size, void* user);
    void (*free)(void* ptr, void* user);
    void* user;
} TubularAllocator;

/* A complete allocator is required. Zero-size alloc returns NULL without a
 * callback; realloc(ptr, 0) frees ptr. free(NULL) is a no-op. */
int tubular_core_allocator_valid(const TubularAllocator* allocator);
void* tubular_core_alloc(const TubularAllocator* allocator, size_t size);
void* tubular_core_realloc(const TubularAllocator* allocator, void* ptr, size_t size);
void tubular_core_free(const TubularAllocator* allocator, void* ptr);

/* One borrowed, random-access byte stream. The caller binds a file/asset to
 * user; core never opens or closes it. Successful reads may be short (including
 * zero at EOF). Callbacks must never return out_read > size. Output values are
 * valid only on success. Concurrent reads require a thread-safe backend. */
typedef struct TubularIo {
    TubularResult (*size)(void* user, uint64_t* out_size);
    TubularResult (*read_at)(void* user, uint64_t offset, void* dst,
                             size_t size, size_t* out_read);
    void* user;
} TubularIo;

TubularResult tubular_core_io_size(const TubularIo* io, uint64_t* out_size);
TubularResult tubular_core_io_read_at(const TubularIo* io, uint64_t offset,
                                     void* dst, size_t size, size_t* out_read);
/* Repeats short reads; returns EOF if the stream ends before size bytes. The
 * destination may have been partially filled on failure. */
TubularResult tubular_core_io_read_exact(const TubularIo* io, uint64_t offset,
                                        void* dst, size_t size);

/* Synchronous fork/join seam. The runner visits each item in [0,item_count)
 * exactly once and joins all work before returning, including on failure.
 * A job processes [begin,end); thread_index is supplied by the runner. */
typedef void (*TubularParallelForFn)(uint32_t begin, uint32_t end,
                                    uint32_t thread_index, void* user);
typedef struct TubularJobs {
    TubularResult (*parallel_for)(void* user, uint32_t item_count,
                                  uint32_t grain_size,
                                  TubularParallelForFn function, void* job_user);
    void* user;
} TubularJobs;

/* NULL jobs (or a NULL callback) executes inline. grain_size 0 selects 1.
 * No threads or allocation are hidden inside core. */
TubularResult tubular_core_parallel_for(const TubularJobs* jobs,
                                        uint32_t item_count, uint32_t grain_size,
                                        TubularParallelForFn function, void* user);

typedef enum TubularLogLevel {
    TUBULAR_LOG_TRACE = 0,
    TUBULAR_LOG_DEBUG = 1,
    TUBULAR_LOG_INFO = 2,
    TUBULAR_LOG_WARN = 3,
    TUBULAR_LOG_ERROR = 4,
    TUBULAR_LOG_OFF = 5
} TubularLogLevel;

typedef struct TubularLog {
    void (*write)(TubularLogLevel level, const char* subsystem,
                   const char* message, void* user);
    void* user;
    TubularLogLevel min_level;
} TubularLog;

/* Borrowed strings valid during the callback only. NULL sink is silent. */
void tubular_core_log(const TubularLog* log, TubularLogLevel level,
                       const char* subsystem, const char* message);

/* Pinned XXH64, xxHash v0.8.3. Stable non-cryptographic hash, independent of
 * host endian/alignment; never use for security or authenticity. data may be
 * NULL only when size == 0; invalid NULL/nonzero input returns 0. */
uint64_t tubular_core_hash64(const void* data, size_t size, uint64_t seed);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif
