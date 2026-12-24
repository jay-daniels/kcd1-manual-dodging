# EV-001 — Standalone source import

- Plan item: MD-001
- Branch: `release/1.0.0-import`
- Draft PR: pending
- Baseline: tested manual-dodge prototype and standalone 1.0.0 packaging candidate
- Status: Planned

## Goal and acceptance criteria

Import the complete editable Manual Dodging 1.0.0 source and packaging into its standalone repository without any generated binaries, original game files, unrelated mods, or local development data.

## Verification

Build the source with the supported retail game and MSVC, check the exact package contents and loader selection, compare relevant outputs to the previous candidate, and distinguish the pending installation/runtime test.
