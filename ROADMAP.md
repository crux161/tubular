# Tubular — Roadmap from RFC to Middleware Suite 1.0

> *"RAD is great, but **Tubular** is open."*

**Source of truth for architecture:** [SEED.md](SEED.md) (RFC) and
[SEED_notes.md](SEED_notes.md) (field notes on the commercial counterparts and
their mitigations). This roadmap turns that proposal into executable
milestones. It does not re-argue the architecture; where it extends the RFC
(platform stances, module stance declarations, the `waka` manifest section)
that is called out inline.

**Sibling plans this roadmap coordinates with:**

| Project | Plan | What Tubular owes it |
| :--- | :--- | :--- |
| `../sage` (engine) | [docs/ROADMAP.md](../sage/docs/ROADMAP.md) — M0–M60, S0–S7, and the V/G/I/D/C tracks | Pack codecs (Crunch), texture cook (Tex), profiler sink (Pulse), module manifests + bundle assembly (Forge) |
| `../sage-lab` (Mochi Club editor) | [SEED.md](../sage-lab/SEED.md) — E0–E9 | SDK-zip-ingestable tools and capability flags; Forge-driven export (E6); Pulse schema sign-off (privacy) |
| `../meiro` (reference game) | [SEED.md](../meiro/SEED.md), [HANDOFF.md](../meiro/HANDOFF.md) — V0–V3 | Nothing for V0. Later: UI/loading video, packaged builds through the Lab export path, opt-in playtest diagnostics |
| `../waka` (scripting language) | [SEED.md](../waka/SEED.md) §12 — W0–W8 | `[waka]` section in `module.toml` (W5.5); profiler zones via `sage_profile` (W8.4) |
| `../sankaku` (frame transport) | [SPEC.md](../sankaku/SPEC.md) | Pilot consumer for the Crunch datagram fast path; framing alignment |
| `../kumo` + `../nimbus-sdk` | KUMO plans, NIMBUS SDK | Declared KUMO stance per module; cross-build CI via `nimbus.toolchain.cmake` |
| `../vibrant` | DESIGN.md | Nothing — adjacent volumetric codec, not a Tubular module (see §17) |

**Status — 2026-12-10:** T0 is complete, qualified on all four targets;
later milestones remain planned. SEED.md and SEED_notes.md remain the
architectural sources. Numbers are identifiers, not a serial schedule. Every
benchmark figure below is a **target to verify**, never a claimed result — the
same honesty rule SAGE's roadmap applies.

---

## 1. What the suite is

Five subsystems (SEED §1–§3) plus a shared core, each adoptable independently
by any SAGE-ecosystem project or an outside studio:

| Module | Replaces (privately benchmarked, never claimed as parity) | Core stack | One-line contract |
| :--- | :--- | :--- | :--- |
| `tubular::video` | Bink Video / Bandivid | `dav1d`, `libwebm`, `pl_mpeg` | Predictable-budget CPU video decode with GPU YUV present, alpha, and an MPEG-1 lite fallback |
| `tubular::crunch` | Oodle Data / Network | `OpenZL`, `Zstd`, `LZ4` | Format-aware structured compression for assets and network, with an explicit fast-path for tiny datagrams |
| `tubular::tex` | Oodle Texture | `bc7enc_rdo`, `KTX2`, OpenZL | RDO-optimized BC1–BC7 cooking with a BC7Prep-equivalent lossless storage layer |
| `tubular::pulse` | RAD Telemetry | `Tracy` + opt-in sink | Local profiling when enabled, transparent inspect-before-send diagnostics otherwise, zero silent telemetry ever |
| `tubular::forge` | Unreal Build Tool | `module.toml` + CMake/Ninja gen | Dependency validation, feature gating, target/bundle assembly, generated C99 config headers |
| `tubular::core` | — | none | Allocator/IO/job/log vtables, error codes, hashing; the only dependency every module may take |

Canonical repository layout (extends SEED §4):

```text
tubular/
├── forge/                      # manifest validator & CMake/Ninja generator (implementation language: decision D1)
├── targets/                    # target profiles: client_full, headless_server, lab_sandbox
├── modules/
│   ├── tubular_core/           # C99 core: alloc, io, jobs shim, log, hash, config
│   ├── tubular_video/
│   ├── tubular_crunch/
│   ├── tubular_tex/
│   └── tubular_pulse/
├── adapters/sage/              # SageAllocator / SageVfs / sage_jobs / sage_profile bridges
│                               # (compile against SAGE headers only; Tubular CI uses mocks)
├── samples/                    # one runnable sample per module — a preset, not an API tour
├── benchmarks/                 # corpora manifests, runners, published reports
├── third_party/                # pinned submodules + per-dependency license manifest
├── tools/                      # crunch_split, crunch_dict, pulse_view, tex_cook CLIs
├── docs/                       # integration guides, decisions records, benchmark reports
└── CMakeLists.txt              # consumes Forge output; modules also build standalone
```

### Module IDs and naming

* Public C API: `tubular_<module>_*` symbols, C99 headers under `include/tubular/`.
* Optional header-only C++17 RAII sugar; no C++ types in public headers.
* Config macros generated per target into `tubular_config.h` (Forge), with a
  default checked-in fallback so plain-CMake consumers build without Forge.
* Suite version macros `TUBULAR_VERSION` / `TUBULAR_ABI_VERSION` live in
  `tubular_core`; each module carries its own semver in its `module.toml`.

---

## 2. Guiding constraints

Adapted from the SAGE roadmap's constraints, tightened for middleware:

1. **Permissive only, patent-free codecs only.** MIT / zlib / BSD / Apache-2.0 /
   public domain. AV1 (royalty-free), MPEG-1 (expired patents), QOA audio only;
   no H.264/HEVC/AAC in-tree, ever. Every vendored dependency gets an entry in
   `third_party/README.md` with upstream commit and audited license, checked by
   CI exactly like SAGE's `sage_boundary_check` vendor manifest gate.
2. **License choice: Apache-2.0** (decision D2, recommended). It matches SAGE,
   carries an explicit patent grant (the point of the whole project), and is
   compatible with static linkage into SAGE (Apache-2.0) and with MPL-2.0
   SAGE·Lab/game code through the one-way SDK boundary.
3. **C99 public boundaries.** Jolt-style isolation: no C++/OS/GPU types in
   public headers. C++ internals (`libwebm`, `Tracy`, the OpenZL decoder) stay
   module-private and must compile `-fno-exceptions -fno-rtti` or be host-only.
   Public headers parse as strict C99 and C++17, tested like SAGE's
   `sage_headers_c99_test`.
4. **Caller owns memory, IO, and threads.** All allocation flows through
   `TubularAllocator`; all IO through a `TubularIo` vtable; parallel work
   through a caller-supplied job-runner callback. No `fopen`, `<fstream>`,
   `getenv` or hidden global state in runtime modules. In SAGE these bridge to
   `SageAllocator` / `SageVfs` / `SageJobPool`; on KUMO this preserves the
   single-heap `relibc` rule by construction.
5. **Forge is required to develop Tubular, never to consume it.** Every release
   ships checked-in generated CMake for each module, so an outside project can
   `add_subdirectory`/`FetchContent` one module with no other tooling.
6. **Predictability over headline ratios.** The commercial counterparts sell
   flat frame budgets; every perf exit criterion below names p50 and p99, not
   averages.
7. **No silent telemetry — architecturally.** Pulse's opt-in rules are compile
   switches and buffer shapes, not configuration (SEED §2.3). This is a
   hard gate for SAGE·Lab sign-off.
8. **Declared platform behavior.** Every module × platform is `native`,
   `reduced`, or `unsupported`, declared in its `module.toml` and enforced in
   CI (the SAGE hardware-profile rule applied to middleware):

   ```toml
   [module]
   name = "tubular_video"
   type = "static_lib"
   [module.platforms]          # v1 extension of the SEED §3 sketch
   macos   = "native"
   linux   = "native"
   windows = "native"
   kumo    = "reduced"         # decode + present, no lite path — see TV1
   ```
9. **Evidence-gated adoption in SAGE.** SAGE's I-track says Tubular Crunch is
   adopted for cook-time ratio first, and runtime only if I0/I3 traces show
   CPU-bound decompression (I4). Tubular publishes the data; it never asks for
   adoption ahead of the gate.
10. **No fabricated comparisons.** Bink/Oodle/Telemetry licenses forbid
    head-to-head benchmarking. Reports compare against open baselines
    (Zstd/LZ4, SVT-AV1/libaom decode, bc7enc/Basis) and cite commercial
    *published* claims only as context.

---

## 3. Where we are today

| Area | Status |
| :--- | :--- |
| Repository, license, CI | **T0 complete**: git + private GitHub remote, Apache-2.0, audited vendor gate; 6/6 native, sanitizer and NIMBUS CI jobs green ([evidence](docs/t0-validation.md)) |
| `tubular_core` | **T0 complete**: C99 caller-owned services, XXH64 pin, standalone CMake, header/linkage tests, sample and SAGE bridges tested with mocks |
| `tubular::forge` | Not started — RFC manifest examples only (SEED §3) |
| `tubular::pulse` | Not started — SAGE ships `sage_profile` (Chrome Trace JSON) with no Tracy bridge yet |
| `tubular::crunch` | Not started — SAGE ships per-chunk LZ4/Zstd in `SAGEPAK2`; Sankaku already has an OpenZL FFI path (pilot material) |
| `tubular::tex` | Not started — SAGE vendors `bc7enc_rdo` + `astc-encoder` directly inside `sage_pack` |
| `tubular::video` | Not started — no video playback exists anywhere in the ecosystem |
| SAGE / Lab / Waka integration | Not started |

The SEED's "Next Steps" (§5) map onto this roadmap as follows; nothing from the
RFC is dropped:

| SEED §5 step | Roadmap milestone |
| :--- | :--- |
| 1. Prototype Forge | **T1** (MVP), hardened in **T2** |
| 2. Benchmark OpenZL + `bc7enc_rdo` on real assets | **TC1** (corpora & baselines), **TC2** (OpenZL), **TX1** (RDO presets) |
| 3. Define the Pulse schema with SAGE·Lab before any network code | **TP2** (schema freeze is its exit gate, signed by Lab) |
| 4. Video test harness (YUV→RGB, alpha, `pl_mpeg` fallback) | **TV1** (harness), **TV2** (presentation), **TV3** (alpha) |

---

## 4. Integration map

Tubular exists to be consumed. This section is the contract side of the
roadmap; each module milestone below names which of these rows it satisfies.

### 4.1 Consumers and how they take delivery

| Consumer | Delivery path | Tubular modules consumed |
| :--- | :--- | :--- |
| **SAGE** (Apache-2.0, C99, CMake) | Dev: sibling checkout via `SAGE_TUBULAR_DIR`. Release: FetchContent pinned to a tag, or vendored under `third_party/` with boundary checks. SDK: CMake package (`TubularConfig.cmake`) inside `sage-sdk` zips | All five; adopters per milestone |
| **SAGE·Lab** (MPL-2.0, C++17, zero embedding) | **Only** through ingested `sage-sdk-*.zip` artifacts: CLI tools (`forge`, `pulse_view`, cook tools), loadable dylibs, and capability/format entries in `sage-sdk.json`. Never a compile-time dependency, never a reverse dependency | Forge (E6 export), Tex (E5 previews), Video (UI/tutorial clips), Pulse (payload viewing) |
| **Meiro** (reference game) | Consumes SAGE only through the published SDK zip; packaged builds assembled through Lab E6/Forge. **No V0 dependency** (HANDOFF §10) | Video (later UI/loading screens), Pulse (opt-in playtest diagnostics), Forge (packaged builds) |
| **Waka** (scripting) | `[waka]` section in `module.toml`; zones via `sage_profile`; a `.wakabind` binding if video entry points are wanted | Forge, Pulse |
| **Sankaku** (frame transport) | Interop test + dictionary-trainer CLI; framing alignment on the existing OpenZL SAO path | Crunch (datagram fast path) |
| **KUMO / NIMBUS** | Cross builds via `nimbus.toolchain.cmake`; per-module stance in manifests; host-only tools excluded from KUMO targets | Crunch decoder, Video (reduced), Core; Forge/Pulse/Tex are host-grade |
| Outside studios | Release tarballs with checked-in CMake or `TubularConfig.cmake`; same one-way rules as SAGE·Lab | Any single module |

### 4.2 Contract details per consumer

**SAGE.**
*`adapters/sage/` bridges `SageAllocator → TubularAllocator`, `SageVfs →
TubularIo`, `SageJobPool → tubular job runner`, and (TP3) `sage_profile ↔
Tubular Pulse`. Adapters compile against SAGE headers only — they are thin
function-pointer bridges with mock-based tests in Tubular CI; the real
integration is exercised in SAGE CI. SAGE-side prerequisites that gate our
integration milestones: **S2** (`libsage_pack` host hooks) for TC4/TX3, **I0/I3
traces** for the TC4 evidence pack, **I4** for runtime adoption, **G5** for
GPU-timestamp ingestion, **M38–M39** for in-engine network consumers (Sankaku
is the pilot before that), **S0** (`sage-sdk.json`) for TB1.*

**SAGE·Lab.**
*The editor ingests SDK zips at runtime and verifies `sage-sdk.json` SHA-256
manifests and ABI. Tubular adds a `tubular` section to that manifest
(module versions, ABI, format magics, capability flags) and ships its host
tools under `bin/`. Lab E5 previews and E6 export consume those tools; Lab also
signs off the Pulse schema v1 (privacy guarantee) before TP2 may exit. Exported
games contain zero Lab code and zero copyleft code — Tubular's permissive
license is what makes that boundary workable.*

**Waka.**
*`[waka] roots = [...]` in `module.toml` lets target profiles strip script
roots (e.g., `ui/` from `headless_server`); `fude` reads the resolved roots
list, never TOML itself. Pulse zones ride `sage_profile` hooks so Waka's
fiber/native-call/reload zones appear in Tracy with no Waka changes (W8.4).*

**Sankaku.**
*Pilots the Crunch datagram path (TC3): tiny-packet LZ4 and trained-dictionary
Zstd profiles, with its existing 23-byte-header, QUIC/UDP frame envelope as the
framing reality check. Interop tests run in both repositories' CI.*

**KUMO / NIMBUS.**
*Every module declares its stance (constraint 8) and CI cross-compiles it with
`../nimbus-sdk/current`. Host-only components (Forge, OpenZL training, Tex
cook, Tracy, `pl_mpeg` if it never fits) are excluded from KUMO targets by
Forge's platform constraints rather than by `#ifdef` drift.*

### 4.3 Shape of the integration

```text
                SAGE ecosystem consumers
   SAGE engine ─ sage·lab ─ meiro ─ waka ─ sankaku ─ kumo/nimbus
        └───────────┬──────────┴────────┴─────────┘
                    │  C99 ABI · CMake packages · sage-sdk.zip · sage-sdk.json
             ┌──────▼──────────────────────────────────┐
             │                Tubular                  │
             │  forge ─ core ─ pulse ─ crunch ─ tex ─ video │
             └──────┬──────────────────────────────────┘
                    │  permissive, pinned, audited vendors
     dav1d · libwebm · pl_mpeg · OpenZL · Zstd/LZ4 · bc7enc_rdo · Tracy
```

---

## 5. Milestone conventions

* Tracks: **T** suite foundations, **TP** Pulse, **TC** Crunch, **TX** Tex,
  **TV** Video, **TB** bundles/SDK/1.0. Waka owns **W**, SAGE owns **M/S**,
  Lab owns **E**, Meiro owns **V** — no collisions.
* Sizes assume 1–3 engineers with strong tooling assistance, sized as focused
  work: **S** ≤ 2 weeks, **M** 3–6 weeks, **L** 7–12 weeks. They are planning
  judgments, not promises.
* Every milestone lists **Depends on** and a verifiable **Exit** — a demo, a
  test, or a published report, mirroring SAGE's exit-criterion discipline.
* "To verify" targets are placeholders until the first measurement; the
  benchmark reports (not this file) carry results.

### Milestone summary

| ID | Milestone | Size | Depends on | Serves |
| :--- | :--- | :--- | :--- | :--- |
| T0 ✓ | Repo, license, CI, `tubular_core` slice | M | — | Everything |
| T1 | Forge MVP: manifest → config + CMake | M | T0 | Everything; Waka W5.5 |
| T2 | Forge targets, bundles, platform stances, `[waka]` | M | T1 | SAGE bundles, Lab E6, Waka |
| TP1 | Tracy integration (toggle, on-demand) | S | T1 | SAGE G5, Waka W8.4 |
| TP2 | Diagnostics schema + 64 KiB ring buffer | M | TP1 | SAGE·Lab sign-off |
| TP3 | `sage_profile` bridge + ecosystem adoption | M | TP2, SAGE G5 | SAGE G5, Waka W8.4 |
| TC1 | Corpora + reproducible benchmark harness | M | T0 | SEED §5.2; SAGE I0 |
| TC2 | OpenZL cook pipeline + generic decoder | L | TC1, T1 | SAGE pack cook |
| TC3 | Datagram fast path + Sankaku pilot | M | TC1 | Sankaku RT, SAGE M38 later |
| TC4 | SAGE `SAGEPAK2` integration + I4 evidence | M | TC2, SAGE S2 | SAGE I4 gate |
| TX1 | RDO presets, cook cache, metrics | M | T0, SAGE texture corpus | SEED §5.2 |
| TX2 | BC7Prep-equivalent mode-split layer | M | TC2, TX1 | Tex storage layer |
| TX3 | `sage_pack` cook + `SAGETEX1` integration | M | TX2, SAGE S2 | SAGE cook, Lab E5 |
| TV1 | Demux/decode core + YUV→RGB harness | L | T0 | SEED §5.4 |
| TV2 | Presentation, audio-mastered clock, budgets | L | TV1 | Predictability claims |
| TV3 | Alpha (side-by-side default) | M | TV2 | UI/VFX overlays |
| TV4 | Player API, SAGE/Lab integration, encode guide | M | TV3, TP3 | Meiro/Lab uptake |
| TB1 | `sage-sdk` packaging + capability manifest | M | T2, all modules | Lab E0/E6, SAGE S0 |
| TB2 | Bundles (`client_full`, `headless_server`, `lab_sandbox`) | M | TB1 | Meiro packaged builds |
| TB3 | 1.0 qualification: fuzz, license, privacy, docs | M | TB2 | Release |

---

## 6. T — Suite foundations

### T0 — Repository, license, CI skeleton & `tubular_core` first slice *(Complete — 2026-12-10)*

**Size:** M

Fixes every structural decision the modules inherit. Deliberately cheap; doing
it late is what is expensive.

- Initialize the git repository and remote; Apache-2.0 `LICENSE`; SPDX headers
  (`/* SPDX-License-Identifier: Apache-2.0 */`) on all sources; README; keep
  SEED.md and SEED_notes.md as the architectural source.
- `tubular_core` first slice (C99, zero dependencies, target < 2 kLOC):
  `TubularAllocator` (alloc/realloc/free + opaque user pointer),
  `TubularIo` (size/read_at; the subset of `SageVfs` that middleware needs),
  job-runner callback (`parallel_for` / `schedule`), log sink, error-code enum,
  XXH64 pin, and the checked-in default `tubular_config.h`.
- CI mirroring SAGE's gates: boundary check (no copyleft markers, no
  `fopen`/`<fstream>`/SDL/editor symbols in runtime modules; vendored-dependency
  manifest with audited licenses), strict C99 + C++17 header-parse tests,
  sanitizer builds, and a matrix of macOS arm64, Linux x86-64, Windows x64,
  plus a KUMO cross-build via `../nimbus-sdk/current`.
- Adapter stubs under `adapters/sage/` compiling against SAGE headers with
  mock-based tests (no SAGE link in Tubular CI).

**Exit:** a sample library builds on all four targets; public headers parse as
C99 and C++17; the license/boundary gate fails loudly on a planted GPL marker;
CI is green on all of it.

**Implementation — 2026-12-10:** Core API and ownership contracts live in
`modules/tubular_core/include/tubular/core.h`; standalone CMake requires no
Forge. `adapters/sage/` bridges allocator, bound VFS path, synchronous job pool
and log sink without a SAGE link in Tubular tests. The offline boundary gate
checks licenses, SPDX, runtime dependencies and exact vendored hashes; negative
tests plant violations, including a GPL marker. D2 is recorded in
`docs/decisions/D2-license.md`. Local native and ASan/UBSan suites pass (7/7
each), the real sibling SAGE headers compile, and NIMBUS cross-compiles core,
the sample and C99/C++17 header objects. All six CI jobs passed at implementation
commit `2613c0c`: macOS arm64, Linux x86-64, Windows x64, macOS/Linux ASan+UBSan,
and KUMO aarch64. See [T0 validation](docs/t0-validation.md) for the run and
commands. KUMO is cross-build-qualified; no target runtime test is claimed. Its
CI job requires a trusted SDK-equipped runner as documented in README.

### T1 — Forge MVP: manifests in, config + CMake out *(Planned)*

**Size:** M — the SEED §5 step 1.

- `module.toml` **schema v1** (SEED §3 extended with `[module.platforms]`
  stances): name, type, public/private deps, features (`default`, `deps`,
  `requires`, `define`), platform constraints. Draft schema frozen as
  decision **D7** after this milestone's lessons.
- Validator: cycle detection, unknown/conflicting deps, feature
  `requires`/`deps` consistency, platform violations — diagnostics name file,
  line, and the offending chain.
- Generator: emits per-target `tubular_config.h` (feature macros), a **flat,
  dumb CMakeLists** (`add_library` / `target_link_libraries` /
  `target_compile_definitions` — no clever macros, per SEED_notes §5), and
  `CMakePresets.json`. Registers every manifest with
  `CMAKE_CONFIGURE_DEPENDS` so a manifest edit re-runs the generator and
  refreshes `compile_commands.json` with zero manual steps.
- CLI: `forge check`, `forge graph`, `forge generate --target`.
- Golden tests compare generated output byte-for-byte, so a debugging session
  on a link error never has to guess whether the fault is manifest, generator,
  emitted CMake, or source.
- Decision **D1** (language): recommend **Rust** — single static binary that
  SAGE·Lab can ship and run from an SDK zip on user machines with no Python
  dependency; the ecosystem already builds Rust tooling (sankaku, paper-play).
  A Python spike is acceptable to de-risk the schema, not to ship.

**Exit:** two example manifests produce a working Ninja build of a sample
target on macOS and Linux; editing a manifest re-generates and refreshes
`compile_commands.json` with no manual step; a deliberately cyclic manifest
fails with a readable chain; generated output is deterministic and
diff-stable.

### T2 — Forge targets, bundles, platform stances & the Waka section *(Planned)*

**Size:** M

- `targets/*.toml`: `include` / `forbid` / `feature_overrides` (SEED §3).
  `forbid` wins over transitive `include` with a one-line diagnostic, and
  feature overrides propagate into the config header.
- Define the three canonical bundles and keep them building in CI from day
  one: `client_full` (all modules), `headless_server` (core + crunch + pulse,
  network sink stripped, scripts/ui stripped), `lab_sandbox` (pulse + video +
  tex cook tools; Forge itself is host-grade).
- Platform stance matrix from `module.toml` validated against the actual
  target triple; KUMO builds refuse host-only modules with a clear error
  instead of a link failure.
- `[waka] roots` parsing and target stripping hooks for `fude` (Waka W5.5);
  resolved roots emitted as machine-readable JSON for the compiler to consume.
- Forge self-hosting check: the Forge binary itself and every bundle are built
  from clean checkouts in CI (no stale out-of-band generation).

**Exit:** `headless_server` builds an SAGE-style headless sample with video
and tex absent; attempting to link video into it produces a single diagnostic
naming the target and the forbid rule; a Waka root marked `ui/` is absent from
the headless bundle's manifest output; CI builds all three bundles.

---

## 7. TP — Tubular Pulse

### TP1 — Tracy integration with the compile-time toggle *(Planned)*

**Size:** S

- `TUBULAR_ENABLE_PROFILER` compile toggle; `TUBULAR_ZONE` macros compiled to
  nothing when off; `TRACY_ON_DEMAND` on by default (SEED_notes §4) so dev
  builds never buffer events until a viewer connects; local loopback/LAN
  streaming only.
- Zones in every Tubular module (decode, decompress, cook steps) from the
  start, so the profiler is useful before the modules are big.

**Exit:** an off build contains zero Tracy symbols (nm gate); an on build
streams a capture of a sample workload to the Tracy viewer; measured overhead
on `REF_HIGH`-class hardware is under 1% on the sample, and the number is
published in the report.

### TP2 — Diagnostics schema, 64 KiB ring buffer & inspect-before-send *(Planned)*

**Size:** M — the SEED §5 step 3.

- Versioned, self-describing diagnostic schema in both JSON (human-readable)
  and CBOR (compact): rolling frame-time histograms, crash breadcrumbs,
  event marks. Fixed **64 KiB statically allocated ring buffer** — no dynamic
  allocation after init, no unbounded growth (SEED_notes §4).
- Explicit user flow: crash/trigger → serialize → present payload locally →
  user inspects → user consents to submit. No background beacons, no hardware
  fingerprinting.
- `TUBULAR_STRIP_TELEMETRY_NET` compile switch removes all network sink code
  for air-gapped/KUMO/privacy-strict builds; `headless_server` and shipping
  bundles default it on.
- `tools/pulse_view`: opens a payload file (JSON or CBOR) offline; the ground
  truth for what "inspectable" means.
- **Hard gate:** schema v1 frozen only with SAGE·Lab review and sign-off
  (privacy guarantees locked before any sink networking exists). Decision
  **D6** records the review.

**Exit:** the ring buffer never exceeds 64 KiB in a forced-overflow test; JSON
and CBOR encoders/decoders agree on a corpus of payloads; `pulse_view` renders
everything the encoder can emit; the strip switch removes every socket symbol
(nm gate); Lab sign-off is recorded in the decision log.

### TP3 — `sage_profile` bridge & ecosystem adoption *(Planned)*

**Size:** M

- Sink bridging `sage_profile` structured events into Tracy, keeping the
  existing Chrome Trace JSON export intact; GPU timestamp ingestion hook for
  SAGE **G5** (Tracy lanes for GPU passes); shipping ring buffer reuses the
  TP2 schema.
- Waka's fiber/native-call/reload zones (emitted through `sage_profile`)
  appear in Tracy with zero Waka changes (W8.4).
- Adoption proof in SAGE: at least two demos gain `--tracy`-style captures
  including render/ECS/audio zones; the adapter lives in `adapters/sage/`
  and the SAGE-side PRs are co-owned with the G5 work.

**Exit:** one SAGE demo run yields both a Tracy capture and a Chrome Trace
JSON whose zone trees agree; the overhead report from TP1 is re-run inside
SAGE and published; Waka zones visible in a capture.

---

## 8. TC — Tubular Crunch

### TC1 — Corpora, benchmark harness & codec defaults *(Planned)*

**Size:** M — the SEED §5 step 2 (data half).

- Assemble representative corpora from assets the ecosystem already owns:
  `SAGEPAK2` chunk payloads, `SAGEMSH2` vertex/index streams (SoA-split and
  interleaved), `SAGESDF1` bricks, BVH node arrays, `SAGEANM1` animation
  tracks, ECS snapshots, `SAGEBIN1` blobs. Every corpus file carries a license
  note (own/CC0).
- `tools/crunch_split`: Structure-of-Arrays splitter (SEED_notes §2) that
  separates interleaved structs into typed streams before compression, and
  reassembles bit-exactly.
- Reproducible runner: fixed commands, hardware recording, size classes from
  4 KiB to 16 MiB, reports p50/p95 for encode and decode; baselines LZ4
  (fast), Zstd-3, Zstd-19, Zstd with dictionary.
- Validate the **fixed-chunk policy** (256 KiB–4 MiB) end to end, including
  the OpenZL caveats it exists to contain (≈10× cook RAM, 500 MB payload
  limit).
- Decision **D3** drafts per-class codec defaults from the data.

**Exit:** published baseline report with checked-in corpora and commands;
every corpus ≤ 4 MiB chunked per policy; the splitter round-trips bit-exactly;
`unstructured` corpus confirms Zstd remains the sane fallback there.

### TC2 — OpenZL cook pipeline & the generic runtime decoder *(Planned)*

**Size:** L

- Host-only training pipeline: per-corpus-class OpenZL graphs (SoA-aware
  delta/transpose/tokenize where the data supports it), with a **graph
  registry**: graph ids and versions recorded in pack metadata so engineer-
  side asset evolution never breaks shipped decoders — the single generic
  runtime decoder handles all trained graphs (SEED §2.2).
- `tubular::crunch` runtime decoder: portable, bounded, no dynamic code, no
  exceptions; hard caps enforced in the API (payload limit → clean error, not
  undefined behavior; cook RSS target ≤ 10× chunk size).
- Unstructured-input detection: when graphs find no structure, fall back to
  Zstd inside the same stream format and report it, instead of shipping
  negative savings.
- KUMO stance: runtime decoder cross-builds via NIMBUS (audit of OpenZL
  decoder sources against the `-fno-exceptions -fno-rtti`, no-stdlib
  constraints; contain or port if it fails — decision recorded). Trainer stays
  host-only.

**Exit (targets to verify):** ≥ 1.25× ratio over `zstd -19` on at least three
structured classes, decode ≥ 400 MB/s on `REF_HIGH`-class hardware; cook RSS
≤ 10× chunk on the full corpus; decoder output bit-identical across
macOS/Linux/Windows, and the KUMO cross-build passes its size/portability
gate; graph-registry test proves a v1 decoder reads v2-trained graphs.

### TC3 — Datagram fast path & the Sankaku pilot *(Planned)*

**Size:** M

- Low-latency packet path: LZ4 and trained-dictionary Zstd profiles,
  selected by packet size class; per-packet framing overhead measured and
  published (SEED_notes §2: tiny packets are where OpenZL headers lose).
- `tools/crunch_dict train`: dictionary trainer driven from corpus captures.
- Sankaku pilot: align with its existing 23-byte-header envelope and OpenZL
  SAO path (`sankaku-openzl-sys`); interop tests run in both CI pipelines
  under emulated loss/reorder.
- Latency targets to verify on `REF_HIGH`-class hardware: p99 encode ≤ 20 µs,
  decode ≤ 10 µs per ~1.2 KB packet including framing.

**Exit:** interop test passes in both repositories; latency and overhead
tables published; recommendation doc for SAGE **M38–M39** (which transport
path to use once in-engine networking exists) written.

### TC4 — SAGE `SAGEPAK2` integration & I4 evidence pack *(Planned)*

**Size:** M

- New `SAGEPAK2` chunk codec id (`CRUNCH`) carrying a graph id; cook side via
  `libsage_pack` host hooks (SAGE **S2**); runtime decode through
  `tubular_crunch` inside `sage_asset`, with the existing LZ4/Zstd/MESHOPT
  codecs untouched and the CPU Zstd path remaining the reference (SAGE I4).
- Capability and format-magic entries for the `sage-sdk.json` manifest (TB1
  consumes them).
- Evidence pack for SAGE's **I4** gate: ratio, decode throughput, cook RAM and
  cook time against the I0/I3 traces and budgets — written so SAGE can adopt
  or decline on data.

**Exit:** a real SAGE pack (demo or Bistro) builds with CRUNCH chunks and
loads through unchanged `SageVfs` paths; per-class ratio/speed table published
next to the I4 recommendation; rollback to Zstd is a manifest flag, not a
code change.

---

## 9. TX — Tubular Tex

> Scope note: Tex v1 covers the desktop **BC1–BC7** path. SAGE's ASTC 4×4
> path on KUMO/Apple stays with `sage_pack`'s existing encoder (see §17).

### TX1 — Cook presets, content-addressed cache & metrics *(Planned)*

**Size:** M — the SEED §5 step 2 (texture half).

- Per-class RDO presets instead of one global lambda (SEED_notes §3):
  aggressive for albedo/diffuse, conservative near-lossless for normal and
  mask maps, non-RDO for UI/SDF. Presets are data files with named classes,
  versioned with the module.
- Content-addressed cook cache: hash source bytes + flags (mirroring
  `libsage_pack`'s XXH64 cache), so expensive RDO encodes rerun only when an
  artist changes an asset.
- Metrics harness: size, encode time, and quality (PSNR/SSIM at minimum;
  evaluate a perceptual metric) across a texture corpus that includes normal
  maps and masks, where `bc7enc_rdo` is most sensitive (SEED_notes §3).
- KTX2 in/out as the interchange container; `bc7enc_rdo` pin audited.

**Exit:** preset documentation and an A/B report (category × quality/size
curves) published; re-cooking unchanged inputs is a no-op; typical edit
workload shows ≥ 95% cache hits; normal-map regression set shows no quality
regression versus today's global-lambda behavior in SAGE.

### TX2 — The BC7Prep-equivalent lossless layer *(Planned)*

**Size:** M

- Split BC7 blocks by mode/endpoint/index planes into OpenZL streams (reusing
  TC2's chunk core) — the CPU substitute for Oodle's BC7Prep (SEED_notes §3):
  block structure is separated so the compressor sees structured, not
  high-entropy, bytes; reassembly on load is plain C, bit-exact, cheap.
- Fallback: unsplit storage for textures where splitting loses; measured,
  not assumed.
- Record decode-side cost at upload (target ≤ 0.2 ms per 1024² texture on
  `REF_HIGH`-class hardware — to verify) and per-platform defaults (decision
  **D5**).

**Exit:** bit-exact GPU-block round-trip on the full corpus; ≥ 5% size
reduction over unsplit storage on ≥ 60% of corpus textures at the stated
upload cost (or the target is revised in the report with evidence); decision
D5 records enabled/disabled defaults.

### TX3 — `sage_pack` cook & `SAGETEX1` integration *(Planned)*

**Size:** M

- `sage_pack`'s texture path calls the host-only Tex cook library: presets,
  cache, mode-split storage; `SAGETEX1` gains the mode-split lossless chunk
  option while keeping the resident mip-tail and streaming layout unchanged.
- Lab E5 previews consume the same presets through SDK tools, so what an
  artist previews is what cooks.
- Benchmark against the M3.5 baselines: load time, VRAM (128 MiB KUMO budget
  untouched — ASTC targets unaffected), and pack size.

**Exit:** sandbox/Bistro texture sets recooked; load time and VRAM within
budget versus baseline; a published matrix showing which targets use
BC7+Tex versus ASTC (KUMO unchanged); Lab preview and cooked result match on
golden textures.

---

## 10. TV — Tubular Video

> Scope note: Tubular Video ships **no audio decoder** in 1.0. The player
> consumes caller-supplied PCM and the caller's audio clock; inside SAGE that
> is `sage_audio` (SEED_notes §1: audio-mastered frame queue).

### TV1 — Demux/decode core & the YUV→RGB harness *(Planned)*

**Size:** L — the SEED §5 step 4 (first half).

- `libwebm` + `dav1d` wrapper: opens WebM/AV1, decodes to planar YUV with
  frame-exact PTS, bounded input/output queues, caller-supplied thread budget.
  We own the demuxer, thread pool and clock (SEED_notes §1) — the API is
  designed for that ownership, not around it.
- `pl_mpeg` path for the lite/fallback tier (single header, zero deps).
- API v0: `tubular_video_open` / `advance` / `frame` exposing planes, strides,
  PTS, and no renderer types.
- Test harness app: Vulkan/Metal via caller hooks, YUV→RGB in a fragment
  shader (SEED §2.1) — a validation vehicle, not a product renderer.
- Fuzzers on demuxer + decode entry points (untrusted media is the threat
  model); KUMO spike: `dav1d` aarch64 + `relibc` cross-build, stance decision
  (**D8**) recorded.
- Binary-size report: full path versus lite path, so `pl_mpeg`'s scope is
  chosen with numbers.

**Exit:** 1080p AV1 plays frame-accurately on macOS and Linux with the
harness; an MPEG-1 file plays through the lite path; fuzzers run in CI with a
seed corpus; KUMO stance recorded (likely `reduced`: decode + present, no
lite path).

### TV2 — Presentation, audio-mastered clock & frame budgets *(Planned)*

**Size:** L

- GPU presentation: plane upload to `R8`/`RG8` textures through caller hooks,
  shader YUV→RGB, no CPU color conversion on the hot path.
- **Audio-mastered frame queue** (SEED_notes §1): presentation driven by the
  caller's audio clock through a lock-free ring buffer; drop or repeat video
  frames rather than ever stalling the render thread; async reads through
  `TubularIo`.
- Encode-profile guidance (SEED_notes §1): SVT-AV1 `--fast-decode 2`
  (documented ~24% cycle cut), film-grain synthesis disabled, tile columns
  matched to worker count — codified in `docs/video-encode.md` with sample
  encodes in the corpus.
- Budget harness: p50/p99 decode+present cost per resolution on
  `REF_HIGH`/`REF_MID`-class hardware and the `KUMO_128M` stance.

**Exit (targets to verify):** steady-state render-thread p99 frame delta
≤ 2 ms at 1080p60 AV1 on `REF_HIGH`; zero audio underruns across a 30-minute
soak with forced decode hitches (seek, loop point); KUMO_128M reduced path
documented with measured numbers.

### TV3 — Alpha & overlays *(Planned)*

**Size:** M

- Default: single-pass side-by-side RGB+Alpha packed into one standard YUV
  frame, split in the YUV→RGB shader (SEED_notes §1 mitigation), premultiplied
  alpha policy documented.
- Optional experiment behind a feature flag: WebM `BlockAdditional` secondary
  alpha track with a second `dav1d` context — kept off the default path
  because of the sync/memory-layout friction the notes describe.
- Overlay testbed: alpha video composited over a 3D scene (the SAGE sandbox
  pattern) with golden-image checks.
- Decision **D4** records the strategy defaults.

**Exit:** alpha overlay golden tests pass on the harness and, later, in SAGE;
memory layout documented; D4 recorded.

### TV4 — Player API, SAGE/Lab integration & sample content *(Planned)*

**Size:** M

- Stable player API: open/play/pause/seek/loop, events, subtitles hook (text
  side is Waka/`sage_ui` territory later).
- SAGE adapter (`adapters/sage/` + SAGE side): textures through `sage_gpu`,
  loop driven by the `sage_app` phases, clock from `sage_audio`; UI-movie
  path via `sage_ui` overlay ordering.
- Lab path: UI/tutorial clips through the SDK-loaded dylib/CLI (E5-era);
  Meiro adoption when its V1+ UI/loading-screen content names it — **pull, not
  push**; Meiro V0 stays dependency-free.
- Sample content: licensed test encodes committed with provenance; published
  decode+present budgets for `REF_HIGH`, `REF_MID`, and `KUMO_128M`.

**Exit:** at least one real ecosystem artifact ships a Tubular Video UI loop;
the budget table and the "predictable frame cost" report (p50/p99, spike
histogram) are published; Meiro/Lab integration PRs merged or scheduled
against their milestones.

---

## 11. TB — Bundles, SDK packaging & 1.0

### TB1 — `sage-sdk` packaging & capability manifest *(Planned)*

**Size:** M

- SAGE-side: Tubular modules build inside the `sage_sdk_zip` target; the SDK
  gains a `tubular` section in `sage-sdk.json` (module versions, ABI version,
  codecs, format magics, capability flags) alongside the existing format
  table; `TubularConfig.cmake` ships for out-of-tree CMake consumers.
- Extend SAGE's `sage_sdk_smoke_test`: the zero-embed `dlopen()` consumer
  exercises Pulse and Crunch; an out-of-tree CMake consumer links one module
  standalone.
- ABI negotiation: bump `TUBULAR_ABI_VERSION` in a test branch and prove Lab
  E0-style ingestion rejects the mismatch with a clear message.

**Exit:** a `sage-sdk` zip built with Tubular off and one with all modules on;
Lab ingests both through its existing SHA-256/ABI flow; the ABI-mismatch test
fails with an actionable error; the dlopen consumer passes.

### TB2 — Bundles & packaged-build proof *(Planned)*

**Size:** M

- Forge builds the three bundles from clean checkouts, with the NIMBUS
  toolchain where the profile requires it; reproducible output (pinned
  submodules, `SOURCE_DATE_EPOCH`), verified by hashing two independent CI
  machines.
- Reference consumer: the **Meiro graybox packaged build** assembled through
  the Lab E6 toolchain/export path (Forge driving target assembly) — proof
  that the suite supports the ecosystem's real packaging flow, not just its
  own samples.
- `headless_server` bundle runs SAGE's headless platform backend as a smoke
  target.

**Exit:** all three bundles build in CI; reproducibility hashes match across
machines; Meiro V0/V1 graybox build launches on `REF_MID` target class; the
headless smoke runs clean.

### TB3 — 1.0 qualification *(Planned)*

**Size:** M

- Fuzz campaign clean across manifest parser, pack decoder, demuxers, graph
  decoder, and Pulse payload parser (untrusted inputs are the whole attack
  surface).
- License audit complete (`third_party/README.md` fully reconciled), privacy
  review of Pulse recorded, security review of IO/syscall surface.
- Documentation pass: integration guides per consumer (SAGE, Lab, Waka,
  Meiro, outside studios), API references, benchmark report book.
- Release policy: semver, N-1 ABI support, deprecation windows, release
  trains aligned to `sage-sdk` versions.

**Exit:** every item in §16 holds; `v1.0.0` tags published per module and for
the suite; consumers pin them.

---

## 12. Sequencing for a small team

Nothing here is a date. The order maximizes early value and retires the
large risks first; SAGE/Lab/Meiro pull the integration milestones when their
own tracks reach for them.

**Rules**

1. No module exits alpha without: a Forge build, the T0 boundary/CI gates,
   and a runnable sample.
2. SAGE-side adoption milestones (TC4, TX3, TP3) start only when their SAGE
   counterpart is actually scheduled: **S2** for pack hooks, **G5** for
   GPU timestamps, **I0/I3** for the TC4 evidence pack.
3. Pulse ships first because it is small, immediately useful (SAGE G5, Waka
   W8.4), and it stress-tests Forge with a tolerant payload.
4. Crunch's *measurement* starts as soon as corpora exist (TC1 needs no
   OpenZL), because every later decision — including SAGE's I4 — is
   data-driven.
5. Video is the long pole; start it in parallel by wave 3 so its budget
   harness matures while Crunch/Tex iterate.

**Waves (recommended order; pull-driven adjustments allowed and expected)**

| Wave | Work |
| :--- | :--- |
| 1 | **T0**, **T1** — repo, core, Forge MVP |
| 2 | **T2**, **TP1**, **TC1** — Forge hardening, first module, measurement |
| 3 | **TP2**, **TC2**, **TV1** — Pulse schema gate; OpenZL pipeline; video core |
| 4 | **TP3**, **TC3**, **TX1**, **TV2** — profiler adoption; Sankaku pilot; Tex presets; presentation/clock |
| 5 | **TC4**, **TX2**, **TV3** — SAGE pack integration + I4 pack; mode-split layer; alpha |
| 6 | **TX3**, **TV4** — SAGE cook; player + SAGE/Lab integration |
| 7 | **TB1**, **TB2** — SDK packaging; bundles + Meiro packaged-build proof |
| 8 | **TB3** — fuzz, license, privacy, docs, 1.0 |

Rough envelope: ~18–24 engineer-months of focused work at these sizes — a
planning judgment for a 1–3 person effort, not a schedule promise.

**Dependency graph**

```text
T0 ──► T1 ──► T2 ────────────────► TB1 ──► TB2 ──► TB3
 │      │       │                    ▲        ▲
 │      ├──► TP1 ──► TP2 ──► TP3 ────┤        │
 │      │                 (needs G5)  │        │
 ├──► TC1 ──► TC2 ──► TC4 (needs S2) ─┤        │
 │      │       └────► TX2 ──► TX3 ───┤        │
 │      └──► TC3 (Sankaku pilot)      │        │
 │                                     │        │
 └──► TV1 ──► TV2 ──► TV3 ──► TV4 ─────┴────────┘
                     (TV4 benefits from TP3 zones in player diagnostics)
```

**External gates Tubular cannot close alone**

| Gate | Owner | Unblocks |
| :--- | :--- | :--- |
| S2 `libsage_pack` host hooks | SAGE | TC4, TX3 |
| I0/I3 traces and budgets | SAGE | TC4 evidence pack (I4) |
| G5 GPU timestamps | SAGE | TP3 |
| M38–M39 networking | SAGE | Crunch in-engine network consumers (Sankaku pilots earlier) |
| Pulse schema sign-off | SAGE·Lab | TP2 exit |
| E5/E6 consumption | SAGE·Lab | TX3 previews, TB2 export proof |
| W5.5 / W8.4 | Waka | T2 `[waka]` test, TP3 zones |
| V1+ naming UI/loading video | Meiro | TV4 adoption |

---

## 13. Decision records to write

Each is a short document in `docs/decisions/` with alternatives and evidence,
written when its milestone closes — not before the data exists. This mirrors
SAGE's practice of recording outside reviews next to milestones.

| ID | Decision | Closes at |
| :--- | :--- | :--- |
| D1 | Forge implementation language (recommend Rust, single static binary) | T1 |
| D2 | Suite license (recommend Apache-2.0) | T0 |
| D3 | Per-class chunk codec defaults for `SAGEPAK2` (Crunch vs Zstd/LZ4) | TC1 → TC4 |
| D4 | Video alpha strategy defaults (side-by-side default) | TV3 |
| D5 | Mode-split lossless layer defaults per platform | TX2 |
| D6 | Pulse diagnostic schema v1 + Lab privacy sign-off | TP2 |
| D7 | `module.toml` schema v1 freeze | T1 → T2 |
| D8 | KUMO stance per module (native/reduced/unsupported), including any OpenZL decoder containment work | TV1, TC2 |
| D9 | Datagram codec recommendation for SAGE M38–M39 | TC3 |
| D10 | Whether Forge drives any SAGE-owned target beyond bundles (additive only; SAGE's CMake remains authoritative) | T2 → TB2 |

---

## 14. Risks & mitigations

Mapped from SEED_notes.md; the "retired in" column is the milestone expected
to close the residual risk, not to eliminate the underlying trade-off.

| Risk | Source | Mitigation | Retired in |
| :--- | :--- | :--- | :--- |
| No turnkey A/V runtime — we own demuxer, threads, clock | notes §1 | Budget-first API; audio-mastered queue; async IO; p99 exits | TV2 |
| AV1 decode spikes on heavy scenes / film grain | notes §1 | Encode profile rules (`--fast-decode 2`, no grain, tile = workers); budget harness | TV2, TV4 |
| Alpha friction (separate track + second decoder) | notes §1 | Side-by-side single-pass default | TV3 |
| `pl_mpeg` size/quality limits | notes §1 | Scope to UI loops/fallback; size report decides the lite tier | TV1 |
| OpenZL ~10× cook RAM, 500 MB payload undefined behavior | notes §2 | Fixed 256 KiB–4 MiB chunking; hard API caps; cook RSS gate | TC2 |
| OpenZL zero gain on unstructured data | notes §2 | Structure detection + Zstd fallback inside the stream; per-class defaults | TC1, TC2 |
| No console hardware decompression offload | notes §2 | Accepted; CPU decode budgets published per profile; consoles out of tree | TC2 (report) |
| Per-packet framing eats tiny-datagram savings | notes §2 | LZ4/dict-Zstd fast path; measured overhead table; Sankaku reality check | TC3 |
| RDO tuning inconsistency across texture classes | notes §3 | Per-class presets; normal/mask regression corpus | TX1 |
| No BC7Prep equivalent | notes §3 | Mode-split OpenZL layer | TX2 |
| Tracy RAM growth on long captures | notes §4 | `TRACY_ON_DEMAND` default | TP1 |
| Opt-in sampling bias | notes §4 | Accepted and documented; diagnostics are products of trust, not statistics | TP2 (doc) |
| Two-layer build debugging (manifest → generator → CMake → C++) | notes §5 | Dumb generated CMake; golden tests; `forge graph`; `CMAKE_CONFIGURE_DEPENDS` | T1 |
| Stale IDE indexing / `compile_commands.json` drift | notes §5 | Generator registered as configure dependency, always in-band | T1 |
| Codec attack surface (untrusted media/packs) | new | Fuzzers from the first milestone that parses bytes; caps in every API | TV1, TC2, TB3 |
| Commercial comparison claims leak in | new | Constraint 10: open baselines only; commercial figures quoted as published context | Every report |
| Scope creep into an engine | new | §17 boundaries; consumers own application logic | Continuous |

---

## 15. Cross-cutting tracks (every milestone)

* **Portability gate.** C99 public headers (C99 + C++17 parse tests); C++
  internals behind module walls with `-fno-exceptions -fno-rtti`; no OS/GPU
  types in headers; `relibc`/KUMO compliance checked per stance in CI.
* **Licensing & provenance.** Vendor manifest with audited licenses; SPDX
  headers; no copyleft markers in runtime modules; dependency additions are
  decision records.
* **Testing.** CTest suite per module; golden files for generated CMake and
  Pulse payloads; golden images for shader paths; bit-exact round-trip tests
  for compressors; fuzzing for every parser of untrusted bytes.
* **Performance publication.** Every module ships a report: commands,
  hardware, p50/p95/p99, memory high-water. Targets in this roadmap get
  replaced by measured values only in reports.
* **Documentation & samples.** One runnable sample per module ("a preset, not
  an API tour"); integration guides per consumer; encode/cook/preset guides
  versioned with the modules.
* **Security & privacy.** Pulse gates (schema sign-off, strip switch); fuzz
  campaigns; no network sink without the strip switch story settled.
* **Versioning.** Module semver in `module.toml`; suite `TUBULAR_VERSION`;
  `TUBULAR_ABI_VERSION` bumps follow the deprecation policy from TB3;
  releases align with `sage-sdk` trains.

---

## 16. Definition of Tubular 1.0

Tubular is 1.0 when all of the following hold — the analogue of SAGE's
"on the AAA path" test:

- [ ] Core + five modules at semver 1.0 with stable C99 ABI and per-module
      integration guides.
- [ ] Each module has at least one in-ecosystem production consumer:
      Pulse in SAGE demos (G5), Crunch in a shipped `SAGEPAK2` pack (I4
      evidence accepted), Tex in the SAGE texture cook, Video in a real
      Meiro/Lab UI-movie, Forge assembling the Meiro packaged build through
      Lab E6.
- [ ] `sage-sdk` zips carry the Tubular capability manifest; Lab ingests,
      verifies, and rejects ABI mismatches correctly; exported games contain
      no copyleft code.
- [ ] Three bundles build reproducibly from clean checkouts on CI, including
      one NIMBUS/KUMO cross-build per supported stance.
- [ ] Benchmark report book published (open baselines only); every target in
      this roadmap either met or explicitly revised with evidence.
- [ ] Fuzz-clean; license audit reconciled; Pulse privacy review recorded;
      no silent telemetry path exists in any build.
- [ ] `headless_server` proves compile-time feature stripping: no video/tex
      code, no telemetry net, scripts stripped.

---

## 17. Scope boundaries / non-goals

* **No consoles in-tree.** NDA-gated platform adapters live out of tree,
  consuming Tubular's public C ABI — same rule as `SageConsoleOps`.
* **No ASTC encoder in Tex v1.** SAGE's ASTC 4×4 path (KUMO, Apple) stays
  with `sage_pack`'s vendored encoder; Tex owns the BC1–BC7 desktop path.
  Revisit only if a target needs ASTC RDO.
* **No audio codec.** Video consumes caller PCM and caller clock
  (`sage_audio` in-engine, `miniaudio` in samples). SAGEAUD1/QOA stay SAGE's.
* **No transport stack.** Crunch ships codecs and framing guidance; Sankaku
  and SAGE M38–M39 own transport. Crunch never opens sockets.
* **No editor.** SAGE·Lab consumes tools via the SDK zip; Tubular ships CLIs
  and dylibs, not UI.
* **No engine dependencies.** Tubular never includes SAGE headers in runtime
  modules; `adapters/sage/` compiles against SAGE headers but SAGE is not a
  build dependency of any module. One-way forever: `SAGE/Lab → Tubular`.
* **No royalty-encumbered codecs.** AV1/MPEG-1/QOA only in 1.0.
* **No silent telemetry, no fingerprinting, ever** — not a setting, an
  architecture.
* **Not a volumetric codec.** `../vibrant` (PNanoVDB) is the adjacent
  project; a future `SAGEVDB1`/Crunch synergy is a post-1.0 conversation.
