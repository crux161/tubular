# Audited dependencies

Every vendored directory must appear here and in `manifest.json`. The offline
boundary gate verifies the exact file set and SHA-256 hashes. Updates require
reviewing the upstream license and refreshing both records; builds never fetch
dependencies from the network.

| Directory | Upstream / version | Exact commit | License | Audit / use |
| :--- | :--- | :--- | :--- | :--- |
| `xxhash/` | [Cyan4973/xxHash](https://github.com/Cyan4973/xxHash), v0.8.3 | `e626a72bc2321cd320e953a0ccf1584cad60f363` | BSD-2-Clause | 2026-12-10: retained upstream copyright, license and disclaimer; unmodified `xxhash.h` and `LICENSE`. Only private, single-shot XXH64 is compiled. Streaming allocation and XXH3 are disabled. |

Tubular-owned sources use Apache-2.0. Vendored files retain their upstream
license and notices; they are not relicensed as Tubular sources. Core has no
external library dependency: the pinned hash implementation compiles inside
its archive and exposes no upstream API.
