# T0 qualification — 2026-12-10

Implementation commit: `2613c0c2fce0b873c088a46101e3cb853c24d671`.

[GitHub Actions qualification run](https://github.com/crux161/tubular/actions/runs/48656855915):
**6/6 jobs passed** in the private `crux161/tubular` repository.

| Job | Evidence |
| :--- | :--- |
| macOS arm64 | Strict build, 7/7 CTests, standalone C-only release build |
| Linux x86-64 | Strict build, 7/7 CTests, standalone C-only release build |
| Windows x64 | MSVC build, 7/7 CTests, standalone C-only release build |
| macOS ASan + UBSan | 7/7 CTests under both sanitizers |
| Linux ASan + UBSan | 7/7 CTests under both sanitizers |
| KUMO aarch64 / NIMBUS | Boundary gate, static core, linked sample, C99/C++17 header objects |

The seven CTests cover caller allocation and failed realloc ownership, bounded
IO and short reads/EOF, inline and delegated jobs, logging, XXH64 golden vectors,
mocked SAGE bridges/error mapping, C/C++ header parsing and linkage, the sample,
the repository boundary gate and its negative suite. The negative suite plants
a GPL marker, forbidden runtime dependencies, missing SPDX, leaked vendor
headers, modified hashes and unlisted dependencies, and checks that they fail.

Windows qualification caught checkout newline conversion and missing MSVC
intrinsic declarations when xxHash streaming/XXH3 are disabled. `.gitattributes`
now preserves upstream bytes, and the private hash wrapper explicitly includes
MSVC's intrinsic declarations. The existing nonempty hash vectors caught the
truncation; their expected values were not changed.

Local verification additionally compiled `tubular_sage` against the real sibling
SAGE headers without linking SAGE. A separate C-only parent project consumed
the root with `add_subdirectory`, linked `tubular::core` and verified a golden
hash without enabling C++, Python, Forge or other modules.

Reproduction:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DTUBULAR_SAGE_INCLUDE_DIR=../sage/include
cmake --build build --parallel
ctest --test-dir build --output-on-failure

cmake -S . -B build-asan -G Ninja -DCMAKE_BUILD_TYPE=Debug -DTUBULAR_SANITIZERS=ON
cmake --build build-asan --parallel
ctest --test-dir build-asan --output-on-failure

cmake -S . -B build-kumo -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE=../nimbus-sdk/current/share/cmake/nimbus.toolchain.cmake \
  -DTUBULAR_BUILD_TESTS=OFF
cmake --build build-kumo --parallel
```

NIMBUS provenance: `0.1.0+abi5-macos-arm64`, published from KUMO commit
`4fec97711849fe0a5c6afae6074b47b6a9a6127f`. The SDK is an external prerequisite;
it is not copied into Tubular. KUMO qualification is a cross-build and link
check, not a claim that the sample ran on hardware or under emulation.

The KUMO CI job was exercised with an ephemeral macOS arm64 runner using the
published sibling SDK. No permanent runner service is installed. Future runs
need an online trusted runner labeled `tubular-kumo` with that SDK at
`../nimbus-sdk/current` relative to the checkout; the workflow intentionally
does not silently skip a missing SDK. Fork pull requests use hosted checks.
