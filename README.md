# {MOD_NAME}

<!-- MOD_TEMPLATE:UNINITIALIZED -->

{MOD_SUMMARY}

- **Game:** {GAME_NAME}
- **Repository:** {MOD_SLUG}

## Overview

Describe the mod's purpose, supported game versions, core features and limitations here. Keep this page useful to players and contributors; do not duplicate development progress or experimental notes.

## Installation and compatibility

See [delivery and installation](docs/DELIVERY.md) for verified package layouts, dependencies, supported versions and installation instructions. No installable release is implied by the existence of this repository.

## Development

- [Contributing](CONTRIBUTING.md): workflow and quality standards.
- [Development plan](docs/MASTER.md): current tasks, review links and tested results.
- [Repository structure](docs/STRUCTURE.md): directory ownership and conventions.
- [Technical reference](docs/TECHNICAL.md): stable architecture and integration details.
- [Delivery contract](docs/DELIVERY.md): source-to-package workflow and release checks.

For a newly created repository, initialize the placeholder metadata once:

```sh
python tools/init_mod.py --name "Example Mod" --game "Example Game" --slug example-mod --summary "A short factual description."
```

This does not create gameplay code, publish files or modify any other repository.
