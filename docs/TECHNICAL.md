# Technical reference — Manual Dodging

**Game:** Kingdom Come: Deliverance. This is a structure for verified decisions, not a statement that implementation exists.

## Architecture

- Source tree and responsibilities: document actual modules and their boundaries.
- Game/engine integration: identify supported game builds, public/native APIs, listeners, hooks, input handling, data formats, and fallback behavior. Reference original files or authoritative documentation; include the version/hash when necessary.
- Lifecycle and persistence: initialization, teardown, save/load, menus, transitions, state ownership and cancellation. Document exactly what is persisted, if anything.
- Performance: hot paths, data/cache invalidation, diagnostics and resource lifetimes. Link measurements from relevant evidence instead of inventing guarantees.

## Compatibility

List tested game versions, platforms, required and optional dependencies, conflicts and load-order assumptions. Distinguish proven compatibility from plausible or untested combinations. Do not include proprietary game originals or undocumented third-party binaries in Git.

## Development environment

Document the actual compiler/interpreter, tool versions, dependency sources, and how the source is built and tested. Exact package output lives in [DELIVERY](DELIVERY.md).
