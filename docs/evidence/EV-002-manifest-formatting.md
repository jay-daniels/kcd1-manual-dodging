# EV-002 — Manifest readability

- Plan item: MD-003
- Branch: `fix/manifest-formatting`
- Draft PR: pending
- Baseline: `6154b65`
- Status: Planned

## Goal and acceptance criteria

Format the compact `mod.manifest` as ordinary indented XML. Preserve all element names, values, order, encoding, and version; no gameplay or native changes.

## Verification

Compare parsed XML trees before and after ignoring formatting whitespace. Rebuild the Main package, compare package contents, and confirm the formatted manifest. Runtime testing is not required for formatting-only XML.
