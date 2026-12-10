/* SPDX-License-Identifier: Apache-2.0 */
#include <tubular/core.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { \
    fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x); return 1; \
} } while (0)

typedef struct Heap { unsigned allocs, reallocs, frees; int fail; } Heap;
static void* heap_alloc(size_t size, void* user)
{
    Heap* heap = (Heap*)user;
    ++heap->allocs;
    return heap->fail ? NULL : malloc(size);
}
static void* heap_realloc(void* ptr, size_t size, void* user)
{
    Heap* heap = (Heap*)user;
    ++heap->reallocs;
    return heap->fail ? NULL : realloc(ptr, size);
}
static void heap_free(void* ptr, void* user)
{
    ++((Heap*)user)->frees;
    free(ptr);
}

static int test_allocator(void)
{
    Heap heap = {0};
    TubularAllocator a = {heap_alloc, heap_realloc, heap_free, &heap};
    TubularAllocator incomplete = {heap_alloc, NULL, heap_free, &heap};
    char* p;
    CHECK(tubular_core_allocator_valid(&a));
    CHECK(!tubular_core_allocator_valid(NULL));
    CHECK(!tubular_core_allocator_valid(&incomplete));
    CHECK(tubular_core_alloc(NULL, 10) == NULL);
    CHECK(tubular_core_alloc(&incomplete, 10) == NULL);
    CHECK(tubular_core_alloc(&a, 0) == NULL);
    tubular_core_free(&a, NULL);
    CHECK(heap.allocs == 0 && heap.frees == 0);
    p = (char*)tubular_core_realloc(&a, NULL, 16);
    CHECK(p && heap.allocs == 1);
    memcpy(p, "kept", 5);
    heap.fail = 1;
    CHECK(tubular_core_realloc(&a, p, 32) == NULL);
    CHECK(strcmp(p, "kept") == 0);
    CHECK(tubular_core_alloc(&a, 4) == NULL);
    heap.fail = 0;
    p = (char*)tubular_core_realloc(&a, p, 32);
    CHECK(p && strcmp(p, "kept") == 0);
    CHECK(tubular_core_realloc(&a, p, 0) == NULL);
    CHECK(heap.allocs == 2 && heap.reallocs == 2 && heap.frees == 1);
    return 0;
}

typedef struct Input { unsigned calls; int mode; } Input;
static TubularResult input_size(void* user, uint64_t* size)
{
    (void)user;
    *size = 5;
    return TUBULAR_OK;
}
static TubularResult input_read(void* user, uint64_t offset, void* dst,
                                size_t size, size_t* count)
{
    Input* input = (Input*)user;
    ++input->calls;
    if (input->mode == 1) { *count = size + 1; return TUBULAR_OK; }
    if (input->mode == 2) { *count = 1; return TUBULAR_ERROR_IO; }
    *count = offset < 5 && size ? 1 : 0;
    if (*count) ((char*)dst)[0] = "hello"[offset];
    return TUBULAR_OK;
}
static int test_io(void)
{
    Input input = {0};
    TubularIo io = {input_size, input_read, &input};
    char bytes[7] = {0};
    uint64_t size = 7;
    size_t count = 9;
    CHECK(tubular_core_io_size(&io, &size) == TUBULAR_OK && size == 5);
    CHECK(tubular_core_io_size(NULL, &size) == TUBULAR_ERROR_ARGUMENT && size == 0);
    CHECK(tubular_core_io_size(&io, NULL) == TUBULAR_ERROR_ARGUMENT);
    CHECK(tubular_core_io_read_exact(&io, 0, bytes, 5) == TUBULAR_OK);
    CHECK(input.calls == 5 && strcmp(bytes, "hello") == 0);
    CHECK(tubular_core_io_read_exact(&io, 0, bytes, 6) == TUBULAR_ERROR_EOF);
    CHECK(tubular_core_io_read_at(&io, 5, bytes, 1, &count) == TUBULAR_OK && count == 0);
    CHECK(tubular_core_io_read_exact(&io, 0, NULL, 0) == TUBULAR_OK);
    CHECK(tubular_core_io_read_exact(NULL, 0, NULL, 0) == TUBULAR_ERROR_ARGUMENT);
    CHECK(tubular_core_io_read_exact(&io, 0, NULL, 1) == TUBULAR_ERROR_ARGUMENT);
    CHECK(tubular_core_io_read_at(&io, 0, bytes, 1, NULL) == TUBULAR_ERROR_ARGUMENT);
    CHECK(tubular_core_io_read_at(&io, UINT64_MAX, bytes, 1, &count) == TUBULAR_ERROR_LIMIT);
    CHECK(tubular_core_io_read_exact(&io, UINT64_MAX - 1, bytes, 2) == TUBULAR_ERROR_LIMIT);
    input.mode = 1;
    CHECK(tubular_core_io_read_at(&io, 0, bytes, 1, &count) == TUBULAR_ERROR_IO && count == 0);
    input.mode = 2;
    CHECK(tubular_core_io_read_at(&io, 0, bytes, 1, &count) == TUBULAR_ERROR_IO && count == 0);
    CHECK(tubular_core_io_read_exact(&io, 0, bytes, 1) == TUBULAR_ERROR_IO);
    return 0;
}

typedef struct Work { uint32_t visits[7]; uint32_t calls, thread; } Work;
static void work(uint32_t begin, uint32_t end, uint32_t thread, void* user)
{
    Work* w = (Work*)user;
    uint32_t i;
    ++w->calls;
    w->thread = thread;
    for (i = begin; i < end; ++i) ++w->visits[i];
}
static TubularResult runner(void* user, uint32_t count, uint32_t grain,
                            TubularParallelForFn function, void* job_user)
{
    uint32_t* seen_grain = (uint32_t*)user;
    *seen_grain = grain;
    function(0, count, 3, job_user);
    return TUBULAR_OK;
}
static void huge_work(uint32_t begin, uint32_t end, uint32_t thread, void* user)
{
    uint32_t* covered = (uint32_t*)user;
    (void)thread;
    *covered += end - begin;
}
static int test_jobs(void)
{
    Work w = {{0}, 0, 0};
    uint32_t i, grain = 0, covered = 0;
    TubularJobs jobs = {runner, &grain};
    CHECK(tubular_core_parallel_for(NULL, 7, 3, work, &w) == TUBULAR_OK);
    CHECK(w.calls == 3 && w.thread == 0);
    for (i = 0; i < 7; ++i) CHECK(w.visits[i] == 1);
    CHECK(tubular_core_parallel_for(&jobs, 7, 0, work, &w) == TUBULAR_OK);
    CHECK(w.calls == 4 && w.thread == 3 && grain == 1);
    for (i = 0; i < 7; ++i) CHECK(w.visits[i] == 2);
    CHECK(tubular_core_parallel_for(&jobs, 0, 1, work, &w) == TUBULAR_OK && w.calls == 4);
    CHECK(tubular_core_parallel_for(NULL, 1, 1, NULL, NULL) == TUBULAR_ERROR_ARGUMENT);
    CHECK(tubular_core_parallel_for(NULL, UINT32_MAX, UINT32_MAX - 1, huge_work, &covered) == TUBULAR_OK);
    CHECK(covered == UINT32_MAX);
    return 0;
}

static void log_write(TubularLogLevel level, const char* subsystem,
                       const char* message, void* user)
{
    unsigned* count = (unsigned*)user;
    if (level == TUBULAR_LOG_WARN && strcmp(subsystem, "test") == 0 &&
        strcmp(message, "hello") == 0) ++*count;
}
static int test_log_and_hash(void)
{
    unsigned count = 0;
    TubularLog log = {log_write, &count, TUBULAR_LOG_WARN};
    unsigned char aligned[80], unaligned[81];
    size_t n;
    tubular_core_log(&log, TUBULAR_LOG_WARN, "test", "hello");
    tubular_core_log(&log, TUBULAR_LOG_DEBUG, "test", "hello");
    tubular_core_log(&log, TUBULAR_LOG_OFF, "test", "hello");
    tubular_core_log(&log, TUBULAR_LOG_WARN, NULL, "hello");
    tubular_core_log(NULL, TUBULAR_LOG_ERROR, "test", "hello");
    CHECK(count == 1);
    log.min_level = TUBULAR_LOG_OFF;
    tubular_core_log(&log, TUBULAR_LOG_WARN, "test", "hello");
    CHECK(count == 1);
    CHECK(strcmp(tubular_core_result_string(TUBULAR_ERROR_EOF), "end of stream") == 0);
    CHECK(strcmp(tubular_core_result_string((TubularResult)123), "unknown error") == 0);
    CHECK(tubular_core_hash64(NULL, 0, 0) == UINT64_C(0xef46db3751d8e999));
    CHECK(tubular_core_hash64("a", 1, 0) == UINT64_C(0xd24ec4f1a98c6e5b));
    CHECK(tubular_core_hash64("abc", 3, 0) == UINT64_C(0x44bc2cf5ad770999));
    CHECK(tubular_core_hash64(NULL, 1, 0) == 0);
    for (n = 0; n < sizeof(aligned); ++n) aligned[n] = (unsigned char)n;
    memcpy(unaligned + 1, aligned, sizeof(aligned));
    /* Golden vectors independently checked with libxxhash 0.8.4. Exercise
     * seeded hashes on both sides of the 32-byte lane boundary. */
    CHECK(tubular_core_hash64(aligned, 0, 42) == UINT64_C(0x98b1582b0977e704));
    CHECK(tubular_core_hash64(aligned, 31, 42) == UINT64_C(0x8340e23e22f83759));
    CHECK(tubular_core_hash64(aligned, 32, 42) == UINT64_C(0x8809e1ca0be25072));
    CHECK(tubular_core_hash64(aligned, 33, 42) == UINT64_C(0x1c682d8884811fdb));
    CHECK(tubular_core_hash64(aligned, 80, 42) == UINT64_C(0x2cdd2142f287fc0b));
    for (n = 0; n <= sizeof(aligned); ++n)
        CHECK(tubular_core_hash64(aligned, n, 42) == tubular_core_hash64(unaligned + 1, n, 42));
    return 0;
}

int main(void)
{
    CHECK(test_allocator() == 0);
    CHECK(test_io() == 0);
    CHECK(test_jobs() == 0);
    CHECK(test_log_and_hash() == 0);
    return 0;
}
