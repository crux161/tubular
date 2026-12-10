/* SPDX-License-Identifier: Apache-2.0 */
#include <tubular/core.h>

const char* tubular_core_result_string(TubularResult result)
{
    switch (result) {
    case TUBULAR_OK: return "success";
    case TUBULAR_ERROR_ARGUMENT: return "invalid argument";
    case TUBULAR_ERROR_LIMIT: return "limit exceeded";
    case TUBULAR_ERROR_MEMORY: return "out of memory";
    case TUBULAR_ERROR_IO: return "I/O error";
    case TUBULAR_ERROR_NOT_FOUND: return "not found";
    case TUBULAR_ERROR_BUSY: return "busy";
    case TUBULAR_ERROR_UNSUPPORTED: return "unsupported";
    case TUBULAR_ERROR_EOF: return "end of stream";
    default: return "unknown error";
    }
}

int tubular_core_allocator_valid(const TubularAllocator* allocator)
{
    return allocator && allocator->alloc && allocator->realloc && allocator->free;
}

void* tubular_core_alloc(const TubularAllocator* allocator, size_t size)
{
    if (!tubular_core_allocator_valid(allocator) || size == 0) return NULL;
    return allocator->alloc(size, allocator->user);
}

void tubular_core_free(const TubularAllocator* allocator, void* ptr)
{
    if (ptr && tubular_core_allocator_valid(allocator))
        allocator->free(ptr, allocator->user);
}

void* tubular_core_realloc(const TubularAllocator* allocator, void* ptr, size_t size)
{
    if (!tubular_core_allocator_valid(allocator)) return NULL;
    if (size == 0) {
        tubular_core_free(allocator, ptr);
        return NULL;
    }
    if (!ptr) return tubular_core_alloc(allocator, size);
    return allocator->realloc(ptr, size, allocator->user);
}

TubularResult tubular_core_io_size(const TubularIo* io, uint64_t* out_size)
{
    if (!out_size) return TUBULAR_ERROR_ARGUMENT;
    *out_size = 0;
    if (!io || !io->size) return TUBULAR_ERROR_ARGUMENT;
    return io->size(io->user, out_size);
}

TubularResult tubular_core_io_read_at(const TubularIo* io, uint64_t offset,
                                     void* dst, size_t size, size_t* out_read)
{
    TubularResult result;
    if (!out_read) return TUBULAR_ERROR_ARGUMENT;
    *out_read = 0;
    if (!io || !io->read_at || (!dst && size)) return TUBULAR_ERROR_ARGUMENT;
    if (size > UINT64_MAX - offset) return TUBULAR_ERROR_LIMIT;
    if (size == 0) return TUBULAR_OK;
    result = io->read_at(io->user, offset, dst, size, out_read);
    if (result != TUBULAR_OK) {
        *out_read = 0;
        return result;
    }
    if (*out_read > size) {
        *out_read = 0;
        return TUBULAR_ERROR_IO;
    }
    return TUBULAR_OK;
}

TubularResult tubular_core_io_read_exact(const TubularIo* io, uint64_t offset,
                                        void* dst, size_t size)
{
    unsigned char* bytes = (unsigned char*)dst;
    size_t done = 0;
    /* Validate zero-length reads too, and reject overflow before touching dst. */
    size_t count = 0;
    TubularResult result = tubular_core_io_read_at(io, offset, dst, 0, &count);
    if (result != TUBULAR_OK || (!dst && size)) return TUBULAR_ERROR_ARGUMENT;
    if (size > UINT64_MAX - offset) return TUBULAR_ERROR_LIMIT;
    while (done < size) {
        result = tubular_core_io_read_at(io, offset + done, bytes + done,
                                         size - done, &count);
        if (result != TUBULAR_OK) return result;
        if (count == 0) return TUBULAR_ERROR_EOF;
        done += count;
    }
    return TUBULAR_OK;
}

TubularResult tubular_core_parallel_for(const TubularJobs* jobs,
                                        uint32_t item_count, uint32_t grain_size,
                                        TubularParallelForFn function, void* user)
{
    uint32_t begin = 0;
    if (!function) return TUBULAR_ERROR_ARGUMENT;
    if (item_count == 0) return TUBULAR_OK;
    if (grain_size == 0) grain_size = 1;
    if (jobs && jobs->parallel_for)
        return jobs->parallel_for(jobs->user, item_count, grain_size, function, user);
    while (begin < item_count) {
        uint32_t remaining = item_count - begin;
        uint32_t end = begin + (remaining < grain_size ? remaining : grain_size);
        function(begin, end, 0, user);
        begin = end;
    }
    return TUBULAR_OK;
}

void tubular_core_log(const TubularLog* log, TubularLogLevel level,
                       const char* subsystem, const char* message)
{
    if (log && log->write && level >= TUBULAR_LOG_TRACE &&
        level < TUBULAR_LOG_OFF && level >= log->min_level && subsystem && message)
        log->write(level, subsystem, message, log->user);
}
