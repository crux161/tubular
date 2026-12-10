/* SPDX-License-Identifier: Apache-2.0 */
#include "tubular_sage.h"

static TubularResult from_sage(SageResult result)
{
    switch (result) {
    case SAGE_OK: return TUBULAR_OK;
    case SAGE_ERR_ARGUMENT: return TUBULAR_ERROR_ARGUMENT;
    case SAGE_ERR_LIMIT: return TUBULAR_ERROR_LIMIT;
    case SAGE_ERR_NOMEM: return TUBULAR_ERROR_MEMORY;
    case SAGE_ERR_NOT_FOUND: return TUBULAR_ERROR_NOT_FOUND;
    case SAGE_ERR_BUSY: return TUBULAR_ERROR_BUSY;
    case SAGE_ERR_UNSUPPORTED: return TUBULAR_ERROR_UNSUPPORTED;
    default: return TUBULAR_ERROR_IO;
    }
}

TubularAllocator tubular_sage_allocator(const SageAllocator* allocator)
{
    TubularAllocator result = {0};
    if (allocator) {
        result.alloc = allocator->alloc;
        result.realloc = allocator->realloc;
        result.free = allocator->free;
        result.user = allocator->user_data;
    }
    return result;
}

static TubularResult io_size(void* user, uint64_t* out_size)
{
    TubularSageIo* context = (TubularSageIo*)user;
    size_t size = 0;
    SageResult result;
    if (!context || !context->vfs || !context->path) return TUBULAR_ERROR_ARGUMENT;
    result = sage_vfs_size(context->vfs, context->path, &size);
    if (result == SAGE_OK) *out_size = (uint64_t)size;
    return from_sage(result);
}

static TubularResult io_read(void* user, uint64_t offset, void* dst,
                             size_t size, size_t* out_read)
{
    TubularSageIo* context = (TubularSageIo*)user;
    if (!context || !context->vfs || !context->path) return TUBULAR_ERROR_ARGUMENT;
    if (offset > SIZE_MAX || size > SIZE_MAX - (size_t)offset)
        return TUBULAR_ERROR_LIMIT;
    return from_sage(sage_vfs_read_range(context->vfs, context->path,
                                         (size_t)offset, dst, size, out_read));
}

TubularIo tubular_sage_io(TubularSageIo* context)
{
    TubularIo result = {io_size, io_read, context};
    return result;
}

static TubularResult parallel_for(void* user, uint32_t count, uint32_t grain,
                                  TubularParallelForFn function, void* job_user)
{
    return from_sage(sage_jobs_parallel_for((SageJobPool*)user, count, grain,
                                            function, job_user));
}

TubularJobs tubular_sage_jobs(SageJobPool* pool)
{
    TubularJobs result = {parallel_for, pool};
    if (!pool) result.parallel_for = NULL;
    return result;
}

static void log_write(TubularLogLevel level, const char* subsystem,
                       const char* message, void* user)
{
    SageLogLevel sage_level;
    (void)user;
    switch (level) {
    case TUBULAR_LOG_TRACE: sage_level = SAGE_LOG_TRACE; break;
    case TUBULAR_LOG_DEBUG: sage_level = SAGE_LOG_DEBUG; break;
    case TUBULAR_LOG_INFO: sage_level = SAGE_LOG_INFO; break;
    case TUBULAR_LOG_WARN: sage_level = SAGE_LOG_WARN; break;
    case TUBULAR_LOG_ERROR: sage_level = SAGE_LOG_ERROR; break;
    default: return;
    }
    sage_log(sage_level, subsystem, message);
}

TubularLog tubular_sage_log(TubularLogLevel min_level)
{
    TubularLog result = {log_write, NULL, min_level};
    return result;
}
