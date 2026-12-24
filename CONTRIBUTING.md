# Contributing

## Start here

Read `README.md`, this guide, `docs/MASTER.md`, and the active branch/PR before changing code. Continue the first open task in the plan unless a different priority is agreed. Read the technical reference and evidence relevant to that task. One mod has one repository and one development plan; do not expand work into another mod without agreement.

## Source of truth

| File | Responsibility |
|---|---|
| `README.md` | Purpose, supported game, features, general installation and development links. |
| `CONTRIBUTING.md` | Stable engineering and review rules. |
| `docs/MASTER.md` | Current development plan and actual status. |
| `docs/TECHNICAL.md` | Verified architecture, interfaces, game integration and compatibility. |
| `docs/DELIVERY.md` | Reproducible build, exact package layout, required dependencies and release gates. |
| `docs/evidence/` | One evidence record per working branch, linking concrete source and checks. |
| `source/`, `tools/`, `tests/` | Editable implementation, reproducible tooling and appropriate tests. |
| `publishing/` | Approved, editable store-page text and selected owned assets; never a second source tree. |

Do not duplicate the plan in README, create a second roadmap, or accumulate handoff files and historical release copies. Put durable decisions in the appropriate technical or delivery document and link them from the plan.

## Branch and review workflow

1. `main` contains the last reviewed, approved, integrated version. Create a descriptively named branch from the current `main` (`feature/...`, `fix/...`, `release/...`, `docs/...`). Do not change `main` directly or force-push it.
2. Start the task in `docs/MASTER.md` and create one `docs/evidence/EV-NNN-topic.md` using [the evidence template](docs/templates/EVIDENCE.md). Record the baseline, problem, success criteria, and planned verification before implementation. Commit the initial evidence and open a draft PR promptly; link the PR and evidence directly from the active plan entry.
3. Keep changes scoped to the task. Push each meaningful, working checkpoint to the same branch. Avoid temporary branches, unrelated rewrites and duplicate handoff/checkpoint files. Normally keep one active runtime/release PR per mod; independent documentation work may use a separate PR.
4. Review the actual diff; run relevant tests and package checks. Update the evidence with measured results and limitations. Move finished items in the plan to completed only when their evidence supports it. A known limitation must be explicit, not disguised as success.
5. Request maintainer approval before merging or publishing, even if automated checks pass. Confirm the merge, resulting `main`, and release package identity. Never delete unmerged branches or change another repository without approval.

## Engineering standards

- Prefer native, documented engine facilities and small explicit interfaces. Separate input, game integration, state, and presentation as their responsibilities warrant; do not introduce classes or layers without a real purpose. Follow the language's idioms and existing conventions.
- Establish facts from the exact game/engine version, original files, official documentation, and real logs. Do not guess event names, memory layouts, arguments or timing. Preserve original material; make narrow changes to intended records, not wholesale overrides unless justified.
- Prefer event-driven work over repeated polling where verified events exist. Timers, listeners, hooks, and cached references must have explicit ownership, bounded lifetimes and teardown. No stale state across loads, menus, or sessions. Avoid modification of persistent save state unless required and documented.
- Native integrations: verify supported build/ABI, ownership, signatures, and loaded module; fail safely on mismatch or collision. Preserve unrelated input and normal game action ownership. Benchmark sensitive paths; don't add hot-path debug I/O, allocations or repeated scans unnecessarily.
- Protect original game files and user saves. Keep references local, read-only, and outside the distributable mod. Remove obsolete paths and unreachable logic when a verified replacement exists; do not retain experimental options in release by accident.
- Keep components small, testable, and comprehensible. Prefer clear names and invariants; comments describe why, not what the code already says. Handle lifecycle, edge cases, errors, cleanup and normal recovery. Avoid needless dependencies or broad refactors.

## Verification and release gates

Choose checks for a concrete question and success criterion. Separate source review, static/schema checks, build, automated tests, installation and live gameplay in reports. For runtime problems, use bounded diagnostic logs, reproduce on a disposable save if appropriate, compare with the baseline, and test the actual supported game build. Never claim a passing Windows build proves gameplay, performance, compatibility or save safety. Where relevant, verify save/load/removal, new game, menu/dialog/cutscene transitions, and longer sessions. Use actual measurements for frame time, memory growth and lifecycle claims; no invented metrics or untested compatibility guarantees.

Produce packages from current source, not a copied old release. Check exact archive contents, XML schema, manifest versions, dependency paths, installer variants, asset rights and applicable third-party license notices. Preserve existing settings and shared dependencies on update/removal. Test deployment with the actual mod manager when relevant. Release diagnostics default off; test utilities and generated diagnostics are not distributable payloads. See [delivery contract](docs/DELIVERY.md).

Before review:

```sh
python tools/validate_layout.py
python tools/check_tracked_artifacts.py
python -m unittest discover -s tests -p "test_*.py"
```

These generic checks cover the repository contract only. Each mod adds its actual build/test commands to the delivery contract; documentation-only changes require only relevant link/diff/content checks. No CI service or language is mandated. The release gate is an explicit verified package test and maintainer approval.

## Publishing and versioning

Use one agreed release version across game manifest, installer information, changelog, archive names and release text; distinguish test revisions from public release numbers. Changelogs describe only changes present in the shipped version. Keep one current local test package per variant, archive superseded builds, and clear test packages after the accepted release. Distribution is separate from Git source. Publish only after explicit approval and an actual package-content review. Use normal issue/PR descriptions that report the work accurately, without claiming methods or results not used.
