/* SPDX-License-Identifier: Apache-2.0 */
#include "tubular_sage.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { \
    fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x); return 1; \
} } while (0)

static unsigned logs, allocations, releases;
static SageLogLevel last_level;
SageResult sage_vfs_size(const SageVfs* vfs, const char* path, size_t* size)
{
    if (strcmp(path, "asset") != 0) return SAGE_ERR_NOT_FOUND;
    *size = vfs->size;
    return vfs->result;
}
SageResult sage_vfs_read_range(const SageVfs* vfs, const char* path, size_t offset,
                               void* dst, size_t size, size_t* count)
{
    if (strcmp(path, "asset") != 0) return SAGE_ERR_NOT_FOUND;
    if (vfs->result != SAGE_OK) return vfs->result;
    *count = offset < vfs->size ? vfs->size - offset : 0;
    if (*count > size) *count = size;
    if (*count) memcpy(dst, vfs->data + offset, *count);
    return SAGE_OK;
}
SageResult sage_jobs_parallel_for(SageJobPool* pool, uint32_t count, uint32_t grain,
                                  SageParallelForFn function, void* user)
{
    ++pool->calls;
    if (pool->result != SAGE_OK) return pool->result;
    if (!grain) return SAGE_ERR_ARGUMENT;
    function(0, count, 2, user);
    return SAGE_OK;
}
void sage_log(SageLogLevel level, const char* subsystem, const char* message)
{
    if (strcmp(subsystem, "adapter") == 0 && strcmp(message, "test") == 0) ++logs;
    last_level = level;
}
static void* alloc_fn(size_t size, void* user)
{
    ++*(unsigned*)user;
    return malloc(size);
}
static void* realloc_fn(void* ptr, size_t size, void* user)
{
    ++*(unsigned*)user;
    return realloc(ptr, size);
}
static void free_fn(void* ptr, void* user)
{
    (void)user;
    ++releases;
    free(ptr);
}
static void work(uint32_t begin, uint32_t end, uint32_t thread, void* user)
{
    *(uint32_t*)user += end - begin + thread;
}
int main(void)
{
    SageAllocator sage_allocator = {alloc_fn, realloc_fn, free_fn, &allocations};
    TubularAllocator allocator = tubular_sage_allocator(&sage_allocator);
    TubularAllocator empty = tubular_sage_allocator(NULL);
    SageVfs vfs = {(const unsigned char*)"hello", 5, SAGE_OK};
    TubularSageIo context = {&vfs, "asset"};
    TubularIo io = tubular_sage_io(&context);
    TubularIo invalid = tubular_sage_io(NULL);
    SageJobPool pool = {0, SAGE_OK};
    TubularJobs jobs = tubular_sage_jobs(&pool);
    TubularJobs inline_jobs = tubular_sage_jobs(NULL);
    TubularLog log = tubular_sage_log(TUBULAR_LOG_INFO);
    const SageResult errors[] = {SAGE_ERR_ARGUMENT, SAGE_ERR_LIMIT, SAGE_ERR_NOMEM,
        SAGE_ERR_NOT_FOUND, SAGE_ERR_BUSY, SAGE_ERR_UNSUPPORTED, SAGE_ERR_RENDER};
    const TubularResult mapped[] = {TUBULAR_ERROR_ARGUMENT, TUBULAR_ERROR_LIMIT,
        TUBULAR_ERROR_MEMORY, TUBULAR_ERROR_NOT_FOUND, TUBULAR_ERROR_BUSY,
        TUBULAR_ERROR_UNSUPPORTED, TUBULAR_ERROR_IO};
    void* ptr = tubular_core_alloc(&allocator, 8);
    uint64_t size;
    uint32_t total = 0;
    size_t i;
    char bytes[6] = {0};
    CHECK(ptr && allocations == 1 && allocator.user == &allocations);
    ptr = tubular_core_realloc(&allocator, ptr, 16);
    CHECK(ptr && allocations == 2);
    tubular_core_free(&allocator, ptr);
    CHECK(releases == 1 && !tubular_core_allocator_valid(&empty));
    CHECK(tubular_core_io_size(&io, &size) == TUBULAR_OK && size == 5);
    CHECK(tubular_core_io_read_exact(&io, 0, bytes, 5) == TUBULAR_OK);
    CHECK(strcmp(bytes, "hello") == 0);
    CHECK(tubular_core_io_read_exact(&io, 0, bytes, 6) == TUBULAR_ERROR_EOF);
    CHECK(tubular_core_io_size(&invalid, &size) == TUBULAR_ERROR_ARGUMENT);
    context.path = "missing";
    CHECK(tubular_core_io_size(&io, &size) == TUBULAR_ERROR_NOT_FOUND);
    context.path = "asset";
    for (i = 0; i < sizeof(errors) / sizeof(errors[0]); ++i) {
        vfs.result = errors[i];
        CHECK(tubular_core_io_size(&io, &size) == mapped[i]);
        CHECK(tubular_core_io_read_exact(&io, 0, bytes, 1) == mapped[i]);
        pool.result = errors[i];
        CHECK(tubular_core_parallel_for(&jobs, 5, 1, work, &total) == mapped[i]);
    }
    CHECK(total == 0);
    pool.result = SAGE_OK;
    CHECK(tubular_core_parallel_for(&jobs, 5, 0, work, &total) == TUBULAR_OK && total == 7);
    CHECK(pool.calls == 8);
    CHECK(tubular_core_parallel_for(&inline_jobs, 5, 5, work, &total) == TUBULAR_OK && total == 12);
    tubular_core_log(&log, TUBULAR_LOG_DEBUG, "adapter", "test");
    CHECK(logs == 0);
    tubular_core_log(&log, TUBULAR_LOG_ERROR, "adapter", "test");
    CHECK(logs == 1 && last_level == SAGE_LOG_ERROR);
    return 0;
}
