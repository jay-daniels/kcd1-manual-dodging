# EV-002 — Manifest readability

- Plan item: MD-003
- Branch: `fix/manifest-formatting`
- Draft PR: [#2](https://github.com/jay-daniels/kcd1-manual-dodging/pull/2)
- Baseline: `6154b65`
- Status: Verified — semantic XML equivalence

## Goal and acceptance criteria

Format the compact `mod.manifest` as ordinary indented XML. Preserve all element names, values, order, encoding, and version; no gameplay or native changes.

## Verification

Compare parsed XML trees before and after ignoring formatting whitespace. Rebuild the Main package, compare package contents, and confirm the formatted manifest. Runtime testing is not required for formatting-only XML.

## Result

All parsed element names, attribute values, field values and child order match exactly after ignoring XML formatting whitespace. UTF-8 declaration, name, author, version, date and description are unchanged. No native source change.
