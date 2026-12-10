# Tubular

> RAD is great, but **Tubular** is open.

Independent C99 middleware for video, structured compression, texture cooking,
profiling and build assembly. [SEED.md](SEED.md) and
[SEED_notes.md](SEED_notes.md) remain the architectural sources;
[ROADMAP.md](ROADMAP.md) tracks delivery.

T0 provides `tubular::core`: caller-owned allocation, random-access IO,
synchronous parallel jobs, logging, result codes, a pinned XXH64 implementation,
version/ABI macros and safe default configuration. The five middleware modules
and Forge are future milestones. Core has no engine, OS or external library
dependency and creates no threads or global runtime state.

Build and verify with CMake 3.21+, a C99/C++17 compiler and Python 3.9+:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/tubular_core_sample
```

The sample inspects and transforms an embedded asset through caller-bound IO
and inline jobs, then prints its XXH64 hash. No external assets are needed.
On multi-configuration generators, build and test with `--config Debug` and
`-C Debug`; the sample is under `build/Debug/` on Windows.

To consume core, no Forge, Python, C++ compiler or network fetch is required:

```cmake
add_subdirectory(path/to/tubular/modules/tubular_core tubular-core)
target_link_libraries(my_app PRIVATE tubular::core)
```

Include `<tubular/core.h>`. Keep the repository's pinned `third_party/xxhash/`
alongside the module. API contracts, ownership and failure behavior are in the
header. Hashes are non-cryptographic. Callback vtables and their borrowed user
data must outlive operations; concurrent use requires caller-provided safety.
NULL jobs run inline and NULL logging is silent. Allocations always require a
complete caller-provided allocator. Short IO reads are supported; exact reads
report EOF when incomplete.

The checked-in `<tubular/tubular_config.h>` defaults profiling off and telemetry
network stripping on. Consumers can define those macros explicitly; Forge will
later provide a generated header earlier on the include path.

Development checks:

```sh
python3 tools/check_boundaries.py
python3 tests/boundary_test.py
cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DTUBULAR_SANITIZERS=ON
cmake --build build-asan --parallel
ctest --test-dir build-asan --output-on-failure
```

Native CI covers macOS arm64, Linux x86-64 and Windows x64, including strict
C99/C++17 header parsing and C/C++ linkage. Linux and macOS also run ASan/UBSan.
Negative boundary tests prove that planted copyleft markers, ambient filesystem
and heap calls, editor/engine references, leaked vendor headers and unrecorded
or modified dependencies fail the gate.

For KUMO, use the published sibling NIMBUS SDK:

```sh
cmake -S . -B build-kumo -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE=../nimbus-sdk/current/share/cmake/nimbus.toolchain.cmake \
  -DTUBULAR_BUILD_TESTS=OFF
cmake --build build-kumo --parallel
```

This builds core, the sample executable and C99/C++17 header objects without
executing target binaries on the host. CI uses a trusted self-hosted macOS arm64
runner labeled `tubular-kumo`, with `../nimbus-sdk/current` relative to its
checkout. The KUMO job fails if the SDK is absent; it never silently skips the
platform. Fork pull requests do not run on this trusted runner.

SAGE bridges live in `adapters/sage/` and compile only against SAGE headers.
Enable the real adapter archive with
`-DTUBULAR_SAGE_INCLUDE_DIR=/path/to/sage/include`. Tubular CI uses mock functions
for the same contracts and never links SAGE. The adapter borrows the allocator,
VFS/path and job pool; it does not own or destroy them. Its log bridge forwards
to the logging policy already selected by SAGE.

Tubular is [Apache-2.0](LICENSE); see [D2](docs/decisions/D2-license.md).
Dependencies retain the notices in [third_party/README.md](third_party/README.md).
