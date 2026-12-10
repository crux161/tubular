# D2 — Apache-2.0 suite license

Accepted 2026-12-10 for T0, following ROADMAP.md §2 and §13.

Tubular-owned source uses Apache-2.0, including the explicit patent grant and
redistribution terms in the root `LICENSE`. Each source carries an SPDX header.
This follows SAGE's license choice and the RFC's permissive middleware boundary.

MIT and BSD-2-Clause were alternatives; Apache-2.0 was selected because the
roadmap calls for an explicit patent grant. Vendored code retains its own
permissive license and notices. The first pin is xxHash v0.8.3 (BSD-2-Clause),
audited in `third_party/README.md` and hash-locked in `manifest.json`.

The boundary gate checks the root license, source SPDX headers, copyleft markers,
vendor license allowlist, exact commits and file hashes. Its negative tests
plant prohibited markers and verify failure. This is a repository policy check;
it does not establish patent clearance for future codecs.
