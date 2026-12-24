# EV-001 — Standalone source import

- Plan item: MD-001
- Branch: `release/1.0.0-import`
- Draft PR: [#1](https://github.com/jay-daniels/kcd1-manual-dodging/pull/1)
- Baseline: tested manual-dodge prototype and standalone 1.0.0 packaging candidate
- Status: Verified — source import and static package contract; standalone runtime pending

## 1. Goal and acceptance criteria

Import the complete editable source and package configuration into its independent repository with reproducible builds. No local logs, saves, unrelated mods, game originals or generated binaries are committed.

## 2. Baseline and known facts

The supported retail game has type25 `perfectBlockDodge` rows and original `CombatDodge` stance/weapon clips. Native combat input uses existing ActionIds for moveback, left, right, jump and block. The ordinary reactive dodge is preserved; the free backstep is independent of defensive immunity. The verified game fingerprint is documented in [delivery](../DELIVERY.md), and native hook addresses and argument signatures in `source/native/dodge_native.cpp`.

Prototype runtime tests confirmed held-direction + fresh Jump dispatch, native lateral timed dodge, free-step animation and native living velocity scaling, repeat gating, and actual block/dodge input exclusion. In the last prototype test, four block requests during dodge and six dodge requests while block held were suppressed; motion arms were observed for all three equipment groups. These are historical observed counts, not a guarantee of every circumstance.

Original ADB FullBody scope has layers 0–2; guard/movement fragments keep their persistent base clip. The mod uses layer 2 with native fade-out, preserving the base guard. Directional tuning patches only 42 backward type25 rows; 16 long/polearm rows adjust alignment, 42 adjust synchronization. Each of the 14 localization PAKs modifies only the existing `perk_dodger_desc` key. Faster Combat 1.3.0's perfect-block PTF variants contain only types 14 and 55 (88 and 188 changed rows respectively), so these specific row sets do not overlap.

## 3. Implementation

Native gameplay source is imported unchanged. Data and localization builders use the installed stock archives. The standalone build accepts explicit input paths and a verified x64 loader archive, with the official MIT license tracked separately. The FOMOD, exact payload allowlist and per-variant ZIP verifier remain included. The original source history is retained in its former development repository; this public source import deliberately excludes private development logs and local paths.

## 4. Verification

Build with `tools/Build-Release.ps1`, run the C++ policy and Python template tests, validate the FOMOD schema, and inspect package contents against the previous 1.0.0 candidate. Verify Git index and relative documentation links.

## 5. Results

The Windows MSVC `/W4 /WX /O2 /MT` build and C++ policy tests passed. All copied native source files are byte-identical to the previous standalone candidate. Both archives rebuilt successfully: exact ZIP entry lists matched the previous candidate; all 14 localization PAKs, loader and license, installer XML and metadata, manifests and documentation matched byte-for-byte. The directional PAK has identical internal XML; only archive timestamp metadata differs. The rebuilt ASI has identical native code and all sections except four bytes in the PE COFF/debug-directory timestamp fields; no executable code difference.

The official FOMOD 5.0 base XSD validation passed, and 36 simulated loader-visibility cases passed. The Python layout, artifact and initialization checks passed. The imported source contains no private local paths, private logs, game originals or compiled binaries.

Rebuilt Main SHA-256: `4f1f73d2f50a8c99c3f2462c410cdec957c880e920d09c561c866c17cf759be1`. Rebuilt Native SHA-256: `a33ffed2dea3b86d6835c6ca8521f444c163fbbea9b72aa6effd5b8bfb991695`. These are build artifacts only; not public release uploads.

## 6. Evaluation and limitations

Prototype gameplay accepted; final standalone Vortex deployment, loader discovery, and runtime validation remain pending. No new compatibility or save safety claim follows from packaging alone.

## 7. Closure

See [development plan](../MASTER.md). Maintainer approved source import and integration on 24 December 2026; final standalone installation and gameplay verification remain pending.
